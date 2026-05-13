"""Create graph from and log a JSON stream, or create graph from a file."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import datetime
import io
import logging
import pathlib
import shutil
from collections.abc import Mapping
from typing import Any

import ijson
import serial
import serial_asyncio
from rich import print as rprint
from tlt_protocol.validation import build_stream_validator

from tlt_protocol import DATA_FORMAT_VERSION
from typing_latency import context, graph, util
from typing_latency import trial as m_trial

logger = logging.getLogger(__name__)

DT_FORMAT = '%Y-%m-%d-%H%M%S'

LIVE_UPDATE_INTERVAL: int = 5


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

    async def process_json_stream(self, serial_port: str) -> None:
        """Process concatenated JSON from serial port, with multiple trials."""
        # Get reader, pass docs to processor

        self._from_serial = True

        # Get the serial port
        try:
            reader, _ = await serial_asyncio.open_serial_connection(
                url=serial_port, baudrate=115200
            )
        except serial.SerialException as e:
            rprint(f'\nSerial port error: {type(e).__name__}')
            rprint(f'Error message: {e}')
            rprint('Run `graph list` or see help for how to list the ports.')
            return

        self._host_static_data = context.host_static_data()

        util.print_welcome_message()

        # Process each document from the stream
        try:
            async for doc in ijson.items(
                reader, '', multiple_values=True, use_float=True
            ):
                self._process_doc(doc)

        except serial.SerialException as e:
            rprint(f'Serial port error: {type(e).__name__}')
            rprint(f'  with message: {e}')

        finally:
            util.close_log(self._log)
            self._log = None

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

    def _process_doc(self, doc: Mapping[str, Any]) -> None:
        """Update trial. Log doc if from serial. Save graph."""
        # Warn once if the incoming doc's protocol version disagrees
        # with what this host understands.
        self._check_data_format_version(doc)

        # Phase 1: warn-only schema + invariants validation on the wire doc.
        # Runs before host-replacement of pre_start/post_end so the firmware
        # contract is what's checked. Downstream dispatch is unchanged.
        self._validate_doc(doc)

        # 'pre_start': Manage user and host data, and log if from serial
        doc_type = doc.get('type')
        if doc_type == 'pre_start':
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
            self.live_graph_update(doc)

        # Write doc to log, if log exists
        util.write_doc_to_log(self._log, doc)

        # 'end': Write final graph, copy files, close log
        if doc_type == 'post_end':
            self._post_end_save_copy_close()

    def _set_or_update_trial(self, doc: Mapping[str, Any]) -> None:
        """Dispatch the update of the current trial based on the document type.

        Args:
            doc: Dict of the streams latest JSON document

        Returns:
            None. The member variable trial is created or updated.

        """
        # pre_start: Create new trial, add user and host data
        doc_type = doc.get('type')
        if doc_type == 'pre_start':
            self._trial = m_trial.Trial()
            self._trial.add_pre_start(doc)
            return

        # Unknown document type, warn
        if doc_type not in (
            'start',
            'ab',
            'end',
            'post_end',
        ):
            logger.warning('Unknown document type: %s', doc.get('type'))
            return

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
        """Run the shared validator, warn on errors. Dispatch is unchanged.

        Phase 1 of the validation plan: report problems but keep the
        existing dispatch behavior. Unknown types fall through to the
        existing ``Unknown document type`` handler; the stream validator
        also flags them, and a double warning is acceptable.
        """
        errors = self._validator.validate(doc)
        if errors:
            logger.warning(
                'Schema validation failed for type=%s: %s',
                doc.get('type', '<no-type>'),
                '; '.join(errors),
            )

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
        being replaced.
        """
        # Create new log
        self._file_stem = datetime.datetime.now().strftime(DT_FORMAT)  # noqa: DTZ005
        self._log = util.new_log_and_close_old(self._log, 'latest')

        # Build the new doc, envelope first
        new_doc: dict[str, Any] = {'type': 'pre_start'}
        new_doc['data_format_version'] = DATA_FORMAT_VERSION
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
        new_doc['cpu_percent_during'] = context.cpu_percent_since_last_call()
        new_doc['device_message_us'] = fw_doc['device_message_us']
        return new_doc

    def _set_user_and_host_data(self, doc: Mapping[str, Any]) -> None:
        """Set user and host data from pre_start document.

        These are set for symmetry with serial mode but not passed to the graph.
        """
        self._host_static_data = doc.get('host_static', {})
        self._user_input = doc.get('user_input', {})

    def live_graph_update(self, doc: Mapping[str, Any]) -> None:
        """Update the live graph if a few more AB documents have arrived."""
        if doc.get('type') == 'ab':
            self._count = (self._count + 1) % LIVE_UPDATE_INTERVAL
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
                util.copy_file_or_to_new('latest.png', self._file_stem + '.png')
            self._trial = None
        # Close and copy log
        util.close_log(self._log)
        self._log = None
        if self._from_serial and self._file_stem is not None:
            shutil.copy('latest.json', self._file_stem + '.json')
        self._file_stem = None
