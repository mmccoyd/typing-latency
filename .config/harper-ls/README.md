# Harper configuration

[Harper](https://github.com/Automattic/harper)
provides grammar and dictionary based spellchecking.
We use it on prose files, not code file.

This configuration must be passed by the editor to
the Harper language server.
The server doesn't have a discovery method to find it.

Neovim can be configured to look here for it,
in `<workspace>/.config/harper-ls/`.

