"""Create graph from and log a JSON stream, or create graph from a file."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import asyncio
import datetime as dt
import io
import logging
import pathlib
import shutil
from collections.abc import Mapping
from typing import Any

import ijson
import serial
import serial_asyncio

from tlt_protocol import DATA_FORMAT_VERSION, build_stream_validator
from typing_latency import context, data, graph, util
from typing_latency import trial as m_trial
from typing_latency.cli.status import StatusUI

logger = logging.getLogger(__name__)

# Log and graph file stem: the wire's ISO 8601 time with - for each :,
# as a colon isn't allowed in a Windows file name
DT_FORMAT = '%Y-%m-%dT%H-%M-%S'

LIVE_UPDATE_INTERVAL: int = 5


class ProtocolValidationError(Exception):
    """Wire doc failed schema or invariants; stream processing aborts."""

    def __init__(self, doc_type: str, errors: list[str]) -> None:
        """Store the failing doc type and the validator's error list."""
        self.doc_type = doc_type
        self.errors = errors
        super().__init__(f'type={doc_type}: {"; ".join(errors)}')


class StreamProcessor:
    """Processes a stream of JSON documents into logged and graphed trials.

    Once constructed with any user input, it has two main entry points.

    -   process_json_stream: process stream and add host context
    -   process_file: process file without adding any extra context

    """

    def __init__(
        self,
        user_input: context.User | None = None,
        *,
        live_graph: bool = False,
        status: StatusUI | None = None,
    ) -> None:
        """Initialize, storing user input and setting remaining to empty."""
        # Host machine data - const after start of process_serial
        self._host_static_data: context.HostStatic | None = None
        # User data - const
        self._user_input = user_input

        # Stream source
        self._from_serial: bool = False

        # State present when within a trial
        self._file_stem: str | None = None  # Timestamp of trial start
        self._trial: m_trial.Trial | None = None
        self._log: io.TextIOWrapper | None = None  # Log to clone serial

        # Live graph tracking
        self._live_graph: bool = live_graph
        self._count: int = 0

        # Protocol version mismatch — warn once per stream
        self._version_warned: bool = False

        # Schema validators (Phase 1: warn-only, no behavior change downstream)
        self._validator = build_stream_validator()

        # Console UI. None means tests or callers that don't want output.
        self._status = status

    async def process_json_stream(self, serial_port: str) -> None:
        """Process concatenated JSON from serial port, with multiple trials."""
        # Get reader, pass docs to processor

        self._from_serial = True

        # Get the serial port
        opened = await self._open_serial(serial_port)
        if opened is None:
            return
        # Hold the writer for the stream's life: a garbage-collected
        # StreamWriter closes the transport, which ends the reader at once.
        reader, writer = opened

        self._host_static_data = context.host_static_data()

        # Session header + initial waiting spinner.
        if self._status is not None:
            self._status.session_start(serial_port, self._user_input)

        # Process each document from the stream
        try:
            async for doc in ijson.items(
                reader, '', multiple_values=True, use_float=True
            ):
                self._process_doc(doc)

        except serial.SerialException as e:
            # Mid-stream physical fault
            if self._status is not None:
                self._status.serial_lost(e, self._partial_log_hint())

        except (ijson.JSONError, ProtocolValidationError) as e:
            # Bytes that don't parse, or a message that fails validation:
            # neither is recoverable mid-stream, so stop.
            self._report_stream_stop(e, self._serial_stop_hint())

        finally:
            writer.close()
            if self._status is not None:
                self._status.session_end()
            util.close_log(self._log)
            self._log = None

    async def _open_serial(
        self, serial_port: str
    ) -> tuple[asyncio.StreamReader, asyncio.StreamWriter] | None:
        """Open the port; report a failure and return None."""
        try:
            return await serial_asyncio.open_serial_connection(
                url=serial_port, baudrate=115200
            )
        except serial.SerialException as e:
            if self._status is not None:
                self._status.serial_open_failed(serial_port, e)
            return None

    def _report_stream_stop(
        self, exc: ijson.JSONError | ProtocolValidationError, hint: str
    ) -> None:
        """Tell the console user why the stream stopped."""
        if self._status is None:
            return
        if isinstance(exc, ProtocolValidationError):
            self._status.protocol_error(exc.doc_type, exc.errors, hint)
        else:
            self._status.not_json(exc, hint)

    def _partial_log_hint(self) -> str | None:
        """Point at the partial log, if a pre_start opened one."""
        return 'Partial log: ./latest.json' if self._log is not None else None

    def _serial_stop_hint(self) -> str:
        """Say where the partial log is, or why a stream fails at its start."""
        # A pre_start opened a log: the partial log is in the current directory
        if self._log is not None:
            return (
                'Stopping stream. '
                'The logged status before the failure is in: ./latest.json'
            )
        # No test had started. A port opened while the tester is mid-message
        # delivers that message's tail, which fails as bad JSON or, where the
        # tail opens with an array's number, as a value that isn't an object.
        return (
            'Stopping stream. No output log had been opened.\n'
            'If a test was running when this started, the stream began '
            'mid-message: start again.'
        )

    def process_file(self, path: str) -> None:
        """Create graph from file with one trial's JSON documents."""
        # Status for current latency experiment trial
        # Add flag to trial of whether to create log file
        # if from file, name image based on it with extension if file exists
        # Could take an image file name as an argument

        # Get file stem for output graph
        self._file_stem = path.removesuffix('.json')

        try:
            with pathlib.Path(path).open(mode='rb') as file:
                # Process each document from the file
                for doc in ijson.items(
                    file, '', multiple_values=True, use_float=True
                ):
                    self._process_doc(doc)

        except FileNotFoundError:
            logger.error(  # noqa: TRY400
                'The input log file "%s" is missing.', path
            )

        except OSError as e:
            # A directory, an unreadable file, and the like
            logger.error(  # noqa: TRY400
                'The input log file "%s" can\'t be read: %s', path, e
            )

        except (ijson.JSONError, ProtocolValidationError) as e:
            # Not JSON, cut off partway through a document, or a message
            # that fails validation. No log is written in file mode, so
            # there's nothing to point at on disk.
            self._report_stream_stop(e, 'Stopping file processing.')

        finally:
            # Stop any lingering waiting spinner started after the
            # in-file trial commit.
            if self._status is not None:
                self._status.session_end()

    def _process_doc(self, doc: Mapping[str, Any]) -> None:
        """Update trial. Log doc if from serial. Save graph."""
        # Every message is a JSON object. A bare number or array parses as
        # JSON, such as the tail of a message's array, but isn't a message.
        if not isinstance(doc, Mapping):
            doc_type = '<not-an-object>'
            raise ProtocolValidationError(
                doc_type,
                [f'expected a JSON object, got {type(doc).__name__}'],
            )

        # Warn once if the incoming doc's protocol version disagrees
        # with what this host understands.
        self._check_data_format_version(doc)

        # Phase 2: schema + invariants validation gates dispatch.
        # Runs before host-replacement of pre_start/post_end so the firmware
        # contract is what's checked. A failure raises ProtocolValidationError;
        # the entry-point catches and tells the console user.
        self._validate_doc(doc)

        doc_type = doc.get('type')

        # 'board_boot': Ignore
        if doc_type == 'board_boot':
            return

        # 'pre_start': Manage user and host data, and log if from serial
        if doc_type == 'pre_start':
            self._count = 0
            if self._from_serial:
                doc = self._start_log_get_host_data(doc)
            else:
                self._set_user_and_host_data(doc)

        if doc_type == 'post_end' and self._from_serial:
            doc = self._post_end_create_new_doc(doc)

        # Set or update the trial
        self._set_or_update_trial(doc)

        # Update graph file if live graph
        if self._live_graph:
            self._live_graph_update(doc)

        # Write doc to log, if log exists
        util.write_doc_to_log(self._log, doc)

        # On post_end, snapshot trial outcomes for the status line
        # before the close-out method drops the trial and file stem.
        commit_snapshot: (
            tuple[int | None, int | None, int | None, str] | None
        ) = None
        if doc_type == 'post_end':
            if self._trial is not None:
                lat = data.Latency.from_list(self._trial.latencies)
                commit_snapshot = (
                    lat.min,
                    lat.median,
                    lat.max,
                    self._file_stem or '',
                )
            self._post_end_save_copy_close()

        # UI updates reflect completed work for this doc type.
        self._emit_doc_status(doc_type, doc, commit_snapshot)

    def _emit_doc_status(
        self,
        doc_type: str | None,
        doc: Mapping[str, Any],
        commit_snapshot: tuple[int | None, int | None, int | None, str] | None,
    ) -> None:
        """Mirror just-finished dispatch work into the status UI."""
        if self._status is None:
            return
        # Match on completed phase. trial_commit needs the snapshot
        # because save_copy_close has already cleared state.
        match doc_type:
            case 'pre_start':
                self._status.trial_begin()
            case 'start':
                self._status.trial_baseline_done()
            case 'ab':
                # Null when the transition measured no latency
                self._status.trial_ab(doc['latency_ms'])
            case 'post_end' if commit_snapshot is not None:
                self._status.trial_commit(*commit_snapshot)
            case _:
                pass

    def _set_or_update_trial(self, doc: Mapping[str, Any]) -> None:
        """Dispatch the update of the current trial based on the document type.

        Args:
            doc: Dict of the stream's latest JSON document

        Returns:
            None. The member variable trial is created or updated.

        """
        # pre_start: Create new trial, add user and host data
        doc_type = doc.get('type')
        if doc_type == 'pre_start':
            self._trial = m_trial.Trial()
            self._trial.add_pre_start(doc)
            return

        # Remaining docs should just be: 'start', 'ab', 'end', 'post_end'.
        # Any others are logged below.

        # Data doc before pre_start, warn and return
        if self._trial is None:
            logger.warning(
                'Received %s document but no pre_start document.',
                doc_type,
            )
            return

        # Process data docs
        match doc.get('type'):
            case 'start':
                self._trial.add_start(doc)
            case 'ab':
                self._trial.add_ab(doc)
            case 'end':
                self._trial.add_end(doc)
            case 'post_end':
                self._trial.add_post_end(doc)
            case _:
                logger.warning(
                    'Incomplete match for document type: %s', doc.get('type')
                )

    def _validate_doc(self, doc: Mapping[str, Any]) -> None:
        """Run the shared validator; raise on any error to abort the stream.

        Phase 2 of the validation plan: validation failure is treated
        as unrecoverable — firmware/protocol drift, not a transient
        glitch — so the entry-point catches the raised
        :class:`ProtocolValidationError`, surfaces a console message,
        and lets the partial log stand for forensics. Truly unknown
        types fail the stream ``oneOf`` and raise here; known-but-
        unhandled types (such as ``board_boot``) pass validation and
        the dispatcher decides what to do with them.
        """
        errors = self._validator.validate(doc)
        if errors:
            raise ProtocolValidationError(doc.get('type', '<no-type>'), errors)

    def _check_data_format_version(self, doc: Mapping[str, Any]) -> None:
        """Warn once if the doc's data_format_version differs from ours.

        Catches firmware/host protocol drift early. Stays a warning rather
        than an error since pre-release protocol bumps are common; the
        user can act on the message.
        """
        if self._version_warned:
            return
        doc_version = doc.get('data_format_version')
        if doc_version is not None and doc_version != DATA_FORMAT_VERSION:
            logger.warning(
                'Protocol version mismatch: doc claims %r, host expects %r. '
                'Further docs may not parse as intended.',
                doc_version,
                DATA_FORMAT_VERSION,
            )
            self._version_warned = True

    def _start_log_get_host_data(
        self, fw_doc: Mapping[str, Any]
    ) -> Mapping[str, Any]:
        """Start log, return new doc with user and host data. During serial.

        Preserves the envelope: data_format_version comes from the host's
        own constant; device_message_us is copied from the firmware doc
        being replaced. device_test_start_ms is copied too, as the test ID.
        """
        # Create new log
        self._file_stem = dt.datetime.now().strftime(DT_FORMAT)  # noqa: DTZ005
        self._log = util.new_log_and_close_old(self._log, 'latest')

        # Build the new doc, envelope first
        new_doc: dict[str, Any] = {'type': 'pre_start'}
        new_doc['data_format_version'] = DATA_FORMAT_VERSION
        new_doc['device_test_start_ms'] = fw_doc['device_test_start_ms']
        new_doc['host_static'] = self._host_static_data
        new_doc['user_input'] = self._user_input
        new_doc['host_dynamic'] = context.host_dynamic_data()
        # device_message_us is emitted last to match the firmware envelope order
        new_doc['device_message_us'] = fw_doc['device_message_us']

        # Mark beginning of CPU percent collection
        _ = context.cpu_percent_since_last_call()

        return new_doc

    def _post_end_create_new_doc(
        self, fw_doc: Mapping[str, Any]
    ) -> Mapping[str, Any]:
        """Return new doc with CPU use during trial.

        Preserves the envelope: data_format_version comes from the host's
        own constant; device_message_us is copied from the firmware doc
        being replaced.
        """
        new_doc: dict[str, Any] = {'type': 'post_end'}
        new_doc['data_format_version'] = DATA_FORMAT_VERSION
        # One decimal matches host_dynamic.cpu_percent; more is just noise.
        new_doc['cpu_percent_during'] = round(
            context.cpu_percent_since_last_call(), 1
        )
        new_doc['device_message_us'] = fw_doc['device_message_us']
        return new_doc

    def _set_user_and_host_data(self, doc: Mapping[str, Any]) -> None:
        """Set user and host data from pre_start document.

        These are set for symmetry with serial mode but not passed to the graph.
        """
        self._host_static_data = doc.get('host_static')
        self._user_input = doc.get('user_input')

    def _live_graph_update(self, doc: Mapping[str, Any]) -> None:
        """Update the live graph if a few more AB documents have arrived."""
        if doc.get('type') == 'ab':
            self._count += 1
            if (
                self._count % LIVE_UPDATE_INTERVAL == 0
                and self._trial is not None
            ):
                graph.save_chart(
                    graph.create_chart(self._trial), 'latest', 'png', 2.0
                )

    def _post_end_save_copy_close(self) -> None:
        """Save final graph, copy files, close log."""
        # Save and copy graph if we have the trial to create it
        if self._trial is not None:
            graph.save_chart(
                graph.create_chart(self._trial), 'latest', 'png', 2.0
            )
            # Copy chart 'latest' to <date_time>
            if self._file_stem is not None:
                util.copy_to_unique_path('latest.png', self._file_stem + '.png')
            self._trial = None
        # Close and copy log
        util.close_log(self._log)
        self._log = None
        if self._from_serial and self._file_stem is not None:
            shutil.copy('latest.json', self._file_stem + '.json')
        self._file_stem = None
