binmark
=======

[![CI](https://github.com/njh/binmark/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/njh/binmark/actions/workflows/ci.yml)

_binmark_ is a markup language and tool for describing binary files, that is easier to
read and write than a continuous stream of hexadecimal characters.

This implementation is a C/C++ library and command line tool.


The following characters are supported:

| Character     | Description                                                    |
|---------------|----------------------------------------------------------------|
| 0-9 and a-f   | A byte as hexadecimal. Must be two characters long.            |
| %nnnnnnnn     | A byte as binary, for flags and bitmaps. Must be eight digits. |
| Whitespace    | Ignored                                                        |
| Colon or Dash | Ignored - useful for improving readability                     |
| .nnn          | An 8-bit decimal integer                                       |
| ""            | A string of ASCII characters                                   |
| #             | The start of a comment - the rest of the line is ignored       |
| \             | Escape sequences (\0 \a \b \f \n \r \t \v and octal like \043) |

This is only a summary. See [GRAMMAR.md](/GRAMMAR.md) for the authoritative definition of the language.


Example
-------

Given the following sample input file, which is reasonably easy to read:

    30             # Packet Type 3: Publish
    .17            # Remaining length (17 bytes)
    0004           # Topic name length
    "test"         # Topic name
    "hello world"  # Payload

The default is to output as a binary stream - visualised here using the hexdump command:

    ./binmark -b tests/fixtures/mqtt_publish.bm | hexdump -C
    00000000  30 11 00 04 74 65 73 74  68 65 6c 6c 6f 20 77 6f  |0...testhello wo|
    00000010  72 6c 64                                          |rld|
    00000013

It is also possible to output as a C data structure:

    ./binmark -c tests/fixtures/mqtt_publish.bm
    uint8_t buffer[] = {
        0x30, 0x11, 0x00, 0x04, 0x74, 0x65, 0x73, 0x74,
        0x68, 0x65, 0x6c, 0x6c, 0x6f, 0x20, 0x77, 0x6f,
        0x72, 0x6c, 0x64
    };

Or as a stream of hexadecimal text:

    ./binmark -x tests/fixtures/mqtt_publish.bm
    301100047465737468656c6c6f20776f726c64


More examples
-------------

Some examples of real-world file formats and network packets:

* [GIF image](/tests/fixtures/3x5_gif_image.bm) - a tiny black and white image, with every field explained
* [PGM image](/tests/fixtures/pgm_feep.bm) - a greyscale image, laid out so that you can see the picture in the hexadecimal
* [PBM image](/tests/fixtures/pbm_smiley.bm) - a black and white image, laid out so that you can see the picture in the binary
* [MIDI file](/tests/fixtures/midi_twinkle.bm) - the first line of "Twinkle, Twinkle, Little Star", with the notes laid out as a table
* [DNS response](/tests/fixtures/ipv4_dns_packet.bm) - an Ethernet frame containing the IPv4 address of google.com
* [MQTT connect packet](/tests/fixtures/mqtt_connect.bm) - as sent by the `mosquitto_pub` command


But why?
--------

I created _binmark_ after the test cases for my Arduino IPv6 library, EtherSia, started to
contain long strings of hexadecimal characters. I decided that these would be better in
separate external files and realised that I had the freedom to decide on the file format,
to make them easier to read and write.

A long stream of hexadecimal is difficult to both read and write - particularly picking 
out the different fields and sections. By adding some whitespace, punctuation and 
comments, it is much easier.

Possible uses:

* Describing expected data for automated tests
* Creating new file formats before tools to generate them exist
* Documenting a data structure in a human-readable way
* An alternative to using a hex editor


Design Decisions
----------------

This was my thought process while designing _binmark_:

* Readable and concise to write for humans
* Simple for a machine to parse and convert
* Streamable - don't require input to be loaded into a buffer before parsing
* ASCII input - try to avoid potential weird character set problems
* Not so complex that there wouldn't be other implementations in other languages


Other Languages
---------------

* JavaScript: https://github.com/njh/binmark-js
* Python: https://github.com/njh/python-binmark
* Ruby: https://github.com/njh/ruby-binmark

All implementations, including this one, should follow [GRAMMAR.md](/GRAMMAR.md).
If one behaves differently, it is a bug in that implementation.


Running the tests
-----------------

The tests use [bats](https://github.com/bats-core/bats-core), version 1.11 or later.
On macOS it can be installed using `brew install bats-core`, or on Debian and Ubuntu using `apt install bats`.

To run all the tests:

    make test

Or just the tests with a name matching a regular expression:

    bats tests --filter octal

To add a test, create a `.bm` file in the `tests/fixtures` directory and a `.expect` file
containing the expected output in hexadecimal. If it should fail, also add a `.error` file
containing the expected error message.


License
-------

`binmark` is licensed under the terms of the MIT license.
See the file [LICENSE](/LICENSE.md) for details.


Naming
------

_binmark_ was originally written in 2016 with the name _hext_.
It was renamed in 2023 to have a unique name that wasn't being used by other projects.


Contact
-------

* Author:    Nicholas J Humfrey
