# Milestone 013: Terminal text editor

Open a text file with `edit /tmp/note`. The editor opens an existing file or
starts a new one. Use the arrow keys to move, Enter for a new line, and
Backspace or Delete to remove characters.

Press Ctrl+S to save to the filesystem and virtual disk. Press Ctrl+Q to exit.
If there are unsaved changes, press Ctrl+Q twice to discard them.
The status line reports save errors. Files are limited to 1024 bytes.

The editor uses the existing RAM filesystem and disk snapshot format. Each
terminal can keep its own editor session when switching with Alt+F1 or Alt+F2.

The QEMU verification entered two lines in the editor, saved them, restarted
the machine with the same test disk and loaded the filesystem again.
