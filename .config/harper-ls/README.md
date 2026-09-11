# Harper configuration

[Harper](https://github.com/Automattic/harper)
provides grammar and dictionary based spellchecking.
We use it on prose files, not code files.

This is lenient toward tech abbreviations and domain specific acronyms,
as much of the repo prose is developer documentation.
Tightening that within the user documentation folder `docs/`
is a future step.

This configuration must be passed by the editor to
the Harper language server.
The server doesn't have a discovery method to find it.

Neovim can be configured to look here for it,
in `<workspace>/.config/harper-ls/`.

