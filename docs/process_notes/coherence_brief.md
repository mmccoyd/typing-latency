# Target audience, intent, review goals

## Audience

The initial users will be keyboard enthusiasts.
Many will have build their own custom keyboard and flashed the firmware for them.
These processes should be easy for them
and the different microcontroller choices will be relevant to them.

The main hoped for audience is people trying to use the tester
as a simple tool
to learn what their latency is for various setups they have.
For them, the simpler the process the better.

Hitting up GihHub for the firmware down load will be a technical process to them,
though might look similar to downloading a small software utility app.
Getting the graph utility installed from the command line via PyPi
could also be more technical for them.

Longer term those are likely the larger set of users,
though that depends on them caring. 

A large fraction of the users may well be technical people,
software developers etc, just from more likeliness to see the tester
and be interested, with an easy inclination to use it.
For them the GitHub and Python processes should be
easy, but should follow good norms.

A few readers may be researchers or system or application
developers interested in system latency. 

The barrier to use is fairly high as the tester board
needs to be assembled. It doesn't require soldering
but does require assembling parts and a wire stripper 
at total cost around $50. 
Many of the keyboard enthusiasts or microcontroller
hobby users will have most of the parts and tool already.

## Documentation goals

-   Be readable for audience that is non-technical but able to assimilate
    a bit of technical detail.
    Some sections can be targeted for a more technical or scientific audience.
-   Explain why general non-technical people might want to use this.
-   Step non-technical users through a simple path of building
    and using the tester to see latencies on their machine.
-   Give the non-technical user an overview understanding of what it is doing.
-   Present some options on the parts, other than the presented simple path.
-   Describe some edge case results they may encounter
    and how to get accurate results.
-   Describe as precisely as possible,
    but readable for the non-technical audience,
    what the tool does from two stand points.
    -   What it means for the user machine's information and security.
    -   How it collects and presents data as an
        accurate measure of the latency.
        Either in a personal use or as part of some latency research.
-   Link to GitHub for downloads etc.
-   Good related work with brief summaries of other work that can be
    consulted. Focused on what is more closely related
    or most informative for the boarder context of computer system
    latency to the end user.
    With most closely related being not modifying an existing keyboard,
    and getting physical photon response from the screen;
    so no software dependencies on the computer,
    beyond having python installed for the optional graphing.
    The deep monitor or gaming cutting edge results eventually impact
    normal user options but is not the dominant focus.
-   As a published scientific author, in computer and AI security,
    do a good job of fairly and honestly
    presenting this tool, which could be useful for other people's research.
-   Small bit of links for developers to the GitHub README_DEV within
    the repo.
    It is an end user tool not a library and PRs are not open
    at the moment.
    So the other developers use is a few that might extend it personally.
    Most likely to tweak the Python graphing.

## Known short falls

-   Images are needed on the examples page.


## Review goals

-   A general pass for cohesion.
-   Major holes that are missing.
-   Thoughts on de-duplicating the three overlapping descriptions of
    -   `01_intro/how_we_measure.md`: which has a science focus
    -   `01_intro/what_firmware_does.md`:  which has a safe software focus
    -   `04_use.md`: which is the tutorial like basic step through
    Achieving that could be a later step, but thoughts on that would help.
-   Cleanup prep for an initial public but beta release only
    mentioned to a keyboard enthusiast group of possible users,
    who know my work designing a few ergonomic keyboards
    well regarded in the community.
    Though once that happens it is out there, and changes become catch up. 



