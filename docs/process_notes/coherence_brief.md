# Target audience, intent, review goals

<!-- spellchecker:ignore uncontracted -->

Guidance on the tone and audience of the documentation.

## Audience

The initial users will be keyboard enthusiasts.
Many will have built their own custom keyboard and flashed the firmware for it.
These processes should be easy for them
and the different microcontroller choices will be relevant to them.

The main hoped for audience is people trying to use the tester
as a simple tool
to learn what their latency is for various setups they have.
For them, the simpler the process the better.

Hitting up GitHub for the firmware download will be a semi-technical process
to them,
though might look similar to downloading a small software utility app.
Getting the graph utility installed from the command line via PyPI
could also be more technical for them.

Longer term those are likely the larger set of users,
though that depends on them caring.

A large fraction of the users may well be technical people,
software developers etc., just from more likeliness to see the tester
and be interested, with an easy inclination to use it.
For them the GitHub and Python processes should be
easy, but should follow good norms.

A few readers may be researchers or system or app
developers interested in system latency.

The barrier to use is fairly high as the tester board
needs to be assembled. It doesn't require soldering
but does require assembling parts and a wire stripper
at total cost around $30.
Many of the keyboard enthusiasts or microcontroller
hobby users will have most of the parts and the tool already.

## Documentation goals

-   Be readable for an audience that's nontechnical but able to assimilate
    a bit of technical detail.
    Some sections can be targeted for a more technical or scientific audience.
-   Explain why general nontechnical people might want to use this.
-   Step nontechnical users through a simple path of building
    and using the tester to see latencies on their machine.
-   Give the nontechnical user an overview understanding of what it's doing.
-   Present some options on the parts, other than the presented simple path.
-   Describe some edge case results they may encounter
    and how to get accurate results.
-   Describe as precisely as possible,
    but readable for the nontechnical audience,
    what the tool does from two standpoints.
    -   What it means for the user machine's information and security.
    -   How it collects and presents data as an
        accurate measure of the latency.
        Either in a personal use or as part of some latency research.
-   Link to GitHub for downloads etc.
-   Good related work with brief summaries of other work that can be
    consulted. Focused on what's more closely related
    or most informative for the broader context of computer system
    latency to the end user.
    With most closely related being not modifying an existing keyboard,
    and getting physical photon response from the screen;
    so no software dependencies on the computer,
    beyond having Python installed for the optional graphing.
    The deep monitor or gaming cutting edge results eventually impact
    normal user options but aren't their dominant focus.
-   Do a good job of fairly and honestly
    presenting this tool, which could be useful for other people's research.
-   Small bit of links for developers to the GitHub `README_DEV` within
    the repo.
    It's an end user tool not a library and PRs aren't open
    at the moment.
    So the other developers' use is a few that might extend it personally.
    Most likely to tweak the Python graphing.


## Settled style decisions (don't re-flag)

These were deliberate choices from the prose editing pass:

- Authorial "we" kept for judgments — single author, academic convention;
  what the tester does is third person or passive,
  and the reader's steps are imperative
- Ordinal numerals (`2nd`, `3rd`) kept as numerals in wiring pin references
- Acronyms (ASCII, AVR, AWG, PVC) not spelled out — audience knows them
- "above" preferred over "preceding"
- Plain AB for the compound ("AB transition", "AB pattern"),
  while the single states stay in code font, `A` and `B`
- Typed characters and on-screen text in code font, not quotes:
  `#`, `###`, `...#▏`, and the cursor `▏`;
  inside a `text` code block, single quotes are fine
- Key names in plain capitals, not code font:
  Backspace, Space, Shift, Enter, Return, and Tab;
  code font stays for typed text and pattern names, such as `backspace1`
- Passive voice kept where the data or hardware event is the natural subject
- `will not type` kept uncontracted in the security notice — emphasis intentional
- Colons followed by capitalized text in label patterns
  (for example, `SAMD21: These...`) — intentional

## Section map

-   `01_intro/operation.md`: has a big-picture walkthrough focus.
-   `01_intro/how_we_measure.md`: has a science focus.
-   `01_intro/what_firmware_does.md`: has a safe software focus.
-   `04_use/basic.md`: is the tutorial-like basic step-through.

## Review goals

-   A general pass for cohesion.
-   Major holes.

