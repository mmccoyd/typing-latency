# Vim basic configuration

Vim config for editing system files, git commits, or low frills development.
It matches NeoVim's core defaults plus some preferences.

Focused on simplicity, fast loading, and security when root.
NeoVim is the main editor, so that gets the heavier feature set.

## Has

-   Core options: cursors, indents, search, color scheme, and netrw
    with treeview.
    As a quick template for getting vim to a simple good state.
-   Slow machines can load with most features off, such as syntax highlighting.
-   Plugins for some broader features
    -   Builtin
        -   netrw with treeview
        -   nohlsearch
        -   comment, matchit

## Next

-   Better logic around `termguicolors`
-   Try to load netrw with an event handler and a loaded flag

## Status

-   The core and nice features in the main file seem the right choices.
-   For fast machines, it needs work on getting and loading plugins.
    -   Maybe list a command to download manually, such as for fugitive.
-   The slow machine setup seems fine, and busybox's vi is likely available.

## Possible additions

- Builtin plugins: justify, codeedit

Easy buffer switch menu by number
:nnoremap <somekeys> :buffers<CR>:buffer<Space>

## Secondary information

### Vim color schemes

-   Dark
    -   nice: retrobox is a little darker than slate
    -   bold: wildcharm, zaibatsu

### Other config files

-   System vimrc should be always loaded first
    -   But it doesn't always exist
    -   It should be at $VIM/vimrc or $VIMRUNTIME/macmap.vim
-   `$VIMRUNTIME/defaults.vim` is loaded if no user config
-   `$VIMRUNTIME/vimrc_example.vim`
-   [sensible-vim plugin](https://github.com/tpope/vim-sensible)

## See also

-   [Vim color wiki](https://github.com/vim/colorschemes/wiki/On-terminal-emulators,-colors,-and-typography)
