# Neovim in container

Neovim is in the container as a utility editor
or as the base for a full development environment.
As fallbacks, Vim and Nano are provided, including a simple Vim config.

These notes just cover having either stock Neovim or
getting some configuration for it.
Python or C++ development notes are in their source trees.

## Stock config

Neovim is provided with no config,
as the bare app is lighter and less surprising than a full dev setup would be.

## Tailored config

A tailored configuration can be created by linking in a host editor
config-directory, assuming one is mounted.
Plugins and Mason tools will be downloaded on first use
after a container rebuild.

```sh
ln -s /workspace/util/ ~/.config/nvim
nvim
```

This assumes the `tl-codev` repo's `compose.override.yaml`
binds `/workspace/util` to the host's Neovim config.
With the default named-volume mount the symlink resolves to an
empty directory and Neovim falls back to stock.

A defensive `RO` mount of `/workspace/util` is advised for security,
as the AI shouldn't need to directly change the editor config.
But that complicates the configuration.
Plugin managers that write back next to the config will fail.
For example, `lazy.nvim` writes `lazy-lock.json` after install,
so the host-side `init.lua` should redirect the lockfile to a
writable location when the config directory is `RO`:

```lua
-- host file: ~/.config/nvim/init.lua
local lazy_opts = {
    spec = { ... },
    defaults = { cond = not vim.g.vscode },
}

-- If this config directory is read-only, redirect lockfile
-- (the case in the dev container's bind-mounted /workspace/util).
if vim.fn.filewritable(vim.fn.stdpath("config")) ~= 2 then
    lazy_opts.lockfile = vim.fn.stdpath("data") .. "/lazy-lock.json"
end

require("lazy").setup(lazy_opts)
```
