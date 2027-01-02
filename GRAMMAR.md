binmark grammar
===============

This document defines the syntax of the _binmark_ language, and the bytes that each part
of it produces. See the [README](/README.md) for an introduction.


Status of this document
-----------------------

This is the authoritative definition of the _binmark_ language. It takes priority over any
other documentation, and over the behaviour of any implementation, including the one in this
repository. If they disagree with this document, then it is a bug in them.

The language is defined by the _Grammar_, _Additional rules_ and _Output_ sections.
The _Notes_ and _Examples_ are only there to help explain it.


Notation
--------

The grammar is written in the EBNF notation used by the
[W3C XML specification](https://www.w3.org/TR/xml/#sec-notation). In summary:

| Notation        | Meaning                                                   |
|-----------------|-----------------------------------------------------------|
| `"abc"`         | The literal characters abc                                |
| `#x0A`          | The character with that hexadecimal value                 |
| `[0-9#x20]`     | Any one of the characters or ranges listed                |
| `[^#x0A]`       | Any one character that is not listed                      |
| `A B`           | A followed by B, with nothing between them                |
| `A \| B`        | A or B                                                    |
| `A?`            | A is optional                                             |
| `A*`            | A is repeated zero or more times                          |
| `A+`            | A is repeated one or more times                           |
| `( A )`         | Grouping                                                  |
| `/* ... */`     | A comment about the grammar                               |


Grammar
-------

```ebnf
binmark       ::= element*
element       ::= ignored | comment | hex-byte | binary-byte | integer | string | escape

ignored       ::= [#x09-#x0D#x20] | ":" | "-"    /* whitespace is \t \n \v \f \r and space */
comment       ::= "#" [^#x0A#x0D]*               /* up to the end of the line */

hex-byte      ::= hex-digit hex-digit
hex-digit     ::= [0-9A-Fa-f]

binary-byte   ::= "%" [01]+

integer       ::= "." "-"? [0-9]+

string        ::= #x22 ( string-char | escape )* #x22
string-char   ::= [#x00-#x21#x23-#x5B#x5D-#x7F]  /* ASCII, except " and \ */

escape        ::= #x5C ( simple-escape | octal-escape )
simple-escape ::= [abfnrtv?#x22#x27#x5C]         /* #x22 is ", #x27 is ', #x5C is \ */
octal-escape  ::= octal-digit octal-digit? octal-digit?
octal-digit   ::= [0-7]
```


Additional rules
----------------

These are part of the language, but can't be expressed clearly in the grammar:

1. Each element is as long as possible. For example `\101` is a single octal escape,
   not `\10` followed by something else.
2. An _integer_ must be between -128 and 255.
3. An _octal-escape_ must not be greater than `\377` (255).
4. A _binary-byte_ must have exactly eight digits.

Input that doesn't match the grammar, or breaks one of these rules, is an error.
Because _binmark_ can be streamed, a parser may already have output the bytes before the error.


Output
------

The output is the bytes produced by each element, in order:

| Element         | Output                                                               |
|-----------------|----------------------------------------------------------------------|
| _ignored_       | Nothing                                                              |
| _comment_       | Nothing                                                              |
| _hex-byte_      | One byte, with the most significant digit first                      |
| _binary-byte_   | One byte, with the most significant bit first                        |
| _integer_       | One byte. Negative numbers are stored as two's complement            |
| _string_        | One byte for each _string-char_ or _escape_, nothing for the quotes  |
| _string-char_   | One byte, the ASCII value of the character                           |
| _octal-escape_  | One byte, with the value of the octal digits                         |
| _simple-escape_ | One byte, from the table below                                       |

| Escape | Byte | Description           |
|--------|------|-----------------------|
| `\a`   | 07   | Alert                 |
| `\b`   | 08   | Backspace             |
| `\t`   | 09   | Horizontal tab        |
| `\n`   | 0A   | Newline (line feed)   |
| `\v`   | 0B   | Vertical tab          |
| `\f`   | 0C   | Form feed             |
| `\r`   | 0D   | Carriage return       |
| `\"`   | 22   | Double quotation mark |
| `\'`   | 27   | Single quotation mark |
| `\?`   | 3F   | Question mark         |
| `\\`   | 5C   | Backslash             |


Notes
-----

* Most elements don't need anything between them: `.6"google"` and `.6 "google"` are the same.
  The exception is a hex byte after a _binary-byte_, _integer_ or _octal-escape_, if its first
  digit could be part of the number: `.10 20` is two bytes, but `.1020` is an integer that is
  out of range.
* The two digits of a _hex-byte_ can't be separated: `0 1` is an error.
* A _binary-byte_ is useful for flags and bitmaps. The leading zeros are required, and the digits
  can't be separated: `%10` and `%0000 0010` are both errors. Each byte needs its own `%`, so
  `%0000001011110000` is also an error.
* A `-` is only a minus sign straight after the `.` of an _integer_. Anywhere else outside
  of a string or comment it is ignored, so `.10-20` is the integer 10 followed by the hex byte 20.
* There is no special meaning for `#`, `%`, `:`, `-`, `.` or whitespace inside a string.
  A line break inside a string is part of the string.
* `\0` isn't a special case, it is an _octal-escape_ with a single digit.
* Comments may contain any characters, but strings are limited to ASCII, because the bytes for
  other characters depend on the character encoding. Use hex bytes or octal escapes instead.


Examples
--------

| Input          | Output           | Notes                                           |
|----------------|------------------|-------------------------------------------------|
| `01:23-45 67`  | `01 23 45 67`    |                                                 |
| `%00000010`    | `02`             |                                                 |
| `%11110000 01` | `F0 01`          |                                                 |
| `%11110000FF`  | `F0 FF`          | F is not a binary digit                         |
| `.192.168.1.1` | `C0 A8 01 01`    |                                                 |
| `.-1 .255`     | `FF FF`          |                                                 |
| `.10-20`       | `0A 20`          |                                                 |
| `.007`         | `07`             | Leading zeros are allowed                       |
| `.65FF`        | `41 FF`          | The integer ends at the first non-digit         |
| `"A\012"`      | `41 0A`          |                                                 |
| `\04141`       | `21 41`          | An octal escape has no more than three digits   |
| `"\128"`       | `0A 38`          | 8 is not an octal digit                         |
| `0 1`          | Error            | _hex-byte_ must have two digits                 |
| `%0000001`     | Error            | _binary-byte_ must have eight digits            |
| `%1111000001`  | Error            | _binary-byte_ must have eight digits            |
| `%00000012`    | Error            | 2 is not a binary digit                         |
| `01 "AB`       | Error            | _string_ must have a closing quote              |
| `.256`         | Error            | _integer_ out of range                          |
| `\400`         | Error            | _octal-escape_ out of range                     |
| `\x41`         | Error            | Not a valid escape                              |
