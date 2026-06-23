Stone
=============

Setup
---------------------
Stone is a Stone client and it builds the backbone of the network. However, it downloads and stores the entire history of Stone transactions (which is currently several GBs); depending on the speed of your computer and network connection, the synchronization process can take anywhere from a few hours to a day or more.

To download Stone, visit [cannacoin.org](https://cannacoin.org).

Running
---------------------
The following are some helpful notes on how to run Stone on your native platform.

### Unix

Unpack the files into a directory and run:

- `bin/stone-qt` (GUI) or
- `bin/stoned` (headless)

### Windows

Unpack the files into a directory, and then run stone-qt.exe.

### OS X

Drag Stone.app to your applications folder, and then run Stone.

### Need Help?

* See the documentation at the [Bitcoin Wiki](https://en.bitcoin.it/wiki/Main_Page)
for help and more information.
* Ask for help on [#stone](http://webchat.freenode.net?channels=stone) on Freenode. If you don't have an IRC client use [webchat here](http://webchat.freenode.net?channels=stone).
* Ask for help in [Stone room](https://gitter.im/Stone_Hub) on Gitter.
* Ask for help in [/./stone/](https://nm.reddit.com/./stone/) on Reddit.
* Ask for help on the [BitcoinTalk](https://bitcointalk.org/) forums, in the [Stone topic](https://bitcointalk.org/index.php?topic=3017838.new#new).

Building
---------------------
The following are developer notes on how to build Stone on your native platform. They are not complete guides, but include notes on the necessary libraries, compile flags, etc.

- [OS X Build Notes](build-osx.md)
- [Unix Build Notes](build-unix.md)
- [Windows Build Notes](build-windows.md)
- [OpenBSD Build Notes](build-openbsd.md)
- [Gitian Building Guide](gitian-building.md)

Development
---------------------
The Stone repo's [root README](/README.md) contains relevant information on the development process and automated testing.

- [Developer Notes](developer-notes.md)
- [Multiwallet Qt Development](multiwallet-qt.md)
- [Release Notes](release-notes.md)
- [Release Process](release-process.md)
- [Source Code Documentation (External Link)](https://dev.visucore.com/bitcoin/doxygen/)
- [Translation Process](translation_process.md)
- [Translation Strings Policy](translation_strings_policy.md)
- [Unit Tests](unit-tests.md)
- [Unauthenticated REST Interface](REST-interface.md)
- [Shared Libraries](shared-libraries.md)
- [BIPS](bips.md)
- [Dnsseed Policy](dnsseed-policy.md)
- [Benchmarking](benchmarking.md)

### Resources
* Discuss on the [BitcoinTalk](https://bitcointalk.org/) forums, in the [Stone topic](https://bitcointalk.org/index.php?topic=3017838.new#new).
* Discuss Smoke development in [Stone room](https://gitter.im/Stone_Hub) on Gitter.
* Discuss Smoke development in [Smoke team](https://keybase.io/tea./stone) on Keybase.

### Miscellaneous
- [Assets Attribution](assets-attribution.md)
- [Files](files.md)
- [Tor Support](tor.md)
- [Init Scripts (systemd/upstart/openrc)](init.md)

License
---------------------
Distributed under the [MIT software license](http://www.opensource.org/licenses/mit-license.php).
This product includes software developed by the OpenSSL Project for use in the [OpenSSL Toolkit](https://www.openssl.org/). This product includes
cryptographic software written by Eric Young ([eay@cryptsoft.com](mailto:eay@cryptsoft.com)), and UPnP software written by Thomas Bernard.
