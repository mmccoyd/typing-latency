# Cursor blinking off

If your cursor blinks, you need to
set it to a non-blinking cursor when you run a test.
A blinking cursor isn't your friend when
trying to detect a typing initiated brightness change.
With a decent
combination of ambient light and screen brightness and contrast,
all the non-blinking standard cursors
work well,
though the block cursor █ provides the best contrast.

Most applications have a preferences item to set a non-blinking cursor style.
Below are options for a few terminals and editors.


## macOS

In the macOS Terminal,
use `printf` to change to a solid cursor.
To restore to a blinking cursor, use the matching odd values.

```sh
printf '\e[2 q'  # block
printf '\e[4 q'  # underscore
printf '\e[6 q'  # bar
```

In the Vim or Neovim GUI applications,
use `:set guicursor=i:STYLE`

```vim
:set guicursor=i:block
:set guicursor=i:hor10
:set guicursor=i:ver10
```


## Linux

In a graphical terminal,
the standard `printf` commands should set the cursor.

```sh
printf '\e[2 q'  # block
printf '\e[4 q'  # underscore
printf '\e[6 q'  # bar
```

In the bare console, use `echo` to turn off the blink
and `printf` to choose the thickness from underscore
through full block.
For more information, see
[Cursor Appearance in the Linux Console](https://linuxgazette.net/137/anonymous.html).


```sh
echo 0 | sudo tee /sys/class/graphics/fbcon/cursor_blink

printf '\e[?2c'  # underscore
printf '\e[?6c'  # block

printf '\e[?0c'  # default
printf '\e[?1c'  # invisible
```

## VSCode

Go to Settings and in the search bar search for 'editor cursor'.
Under 'Cursor Blinking', choose solid.

<!-- spellchecker:ignore fbcon -->
