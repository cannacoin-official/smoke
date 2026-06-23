Cannacoin Stone ($STONE)
=====================================

https://cannacoin.org

What is Cannacoin Stone?
------------------------

Cannacoin Stone ($STONE) is a decentralised digital currency with near-instant transaction speeds and negligible transaction fees built upon Proof of Stake 3.0 (PoSV3, BPoS).

For more information about Stone itself, see https://cannacoin.org.

What is this software?
----------------------

This is the reference implementation of the Cannacoin Stone protocol. It is built upon Bitcoin Core 0.13.2 with patches from newer Bitcoin Core versions to offer performance enhancements, wider compatibility with third party services, and a more advanced base.

For more information, as well as an immediately useable binary version of the Stone software, see https://cannacoin.org.

Building from Source
--------------------

See the platform-specific build guides in the `doc/` directory:

- [Unix/Linux](doc/build-unix.md)
- [macOS](doc/build-osx.md)
- [Windows](doc/build-windows.md)
- [OpenBSD](doc/build-openbsd.md)

### Quick Start (Linux/Ubuntu)

```bash
# Install dependencies
sudo apt-get install build-essential libtool autotools-dev automake pkg-config \
  libssl-dev libevent-dev bsdmainutils libboost-all-dev libminiupnpc-dev \
  libzmq3-dev libqt5gui5 libqt5core5a libqt5dbus5 qttools5-dev \
  qttools5-dev-tools libprotobuf-dev protobuf-compiler libqrencode-dev

# Build
./autogen.sh
./configure
make -j$(nproc)

# Run daemon
./src/stoned -daemon

# Run Qt wallet
./src/qt/stone-qt
```

### Configuration

Create `~/.stone/stone.conf`:
```
rpcuser=stonerpc
rpcpassword=<secure-random-password>
staking=1
```

License
-------

Cannacoin Stone is released under the terms of the MIT license. See [COPYING](COPYING) for more information or see https://opensource.org/licenses/MIT.

Development Process
-------------------

The `master` branch is regularly built and tested, but is not guaranteed to be completely stable. [Tags](https://github.com/cannacoin-official/cannacoin-stone/tags) are created regularly to indicate new official, stable release versions of Stone.

Change log can be found in [CHANGELOG.md](CHANGELOG.md).

The contribution workflow is described in [CONTRIBUTING.md](CONTRIBUTING.md).

Testing
-------

Testing and code review might be the bottleneck for development. Please help out by testing other people's pull requests, and remember this is a security-critical project where any mistake might cost people lots of money.

### Automated Testing

Developers are strongly encouraged to write [unit tests](/doc/unit-tests.md) for new code, and to submit new unit tests for old code. Unit tests can be compiled and run (assuming they weren't disabled in configure) with: `make check`

There are also [regression and integration tests](/qa) of the RPC interface, written in Python, that are run automatically on the build server.
These tests can be run (if the [test dependencies](/qa) are installed) with: `qa/pull-tester/rpc-tests.py`

### Manual Quality Assurance (QA) Testing

Changes should be tested by somebody other than the developer who wrote the code. This is especially important for large or high-risk changes. It is useful to add a test plan to the pull request description if testing the changes is not straightforward.
