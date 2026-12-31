Binmark for BBEdit
==================

A language module that adds syntax highlighting for _binmark_ (`.bm`) files to
[BBEdit](https://www.barebones.com/products/bbedit/).


Installing
----------

Run the install script and then restart BBEdit:

    ./install.sh

Or copy `Binmark.plist` to this folder yourself:

    ~/Library/Application Support/BBEdit/Language Modules/

To uninstall, delete `Binmark.plist` from that folder and restart BBEdit.


What is highlighted
-------------------

| Element                            | Shown as   |
|------------------------------------|------------|
| Comments                           | Comment    |
| Strings, including any escapes     | String     |
| Hex bytes, such as `3B`            | Number     |
| Decimal integers, such as `.17`    | Number     |
| Escapes outside of a string        | Number     |
| Colons and dashes                  | Plain text |

A string without a closing quote continues to the end of the file.
