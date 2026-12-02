# FIX-4.4-parser

**Header-only C++20 library** for streaming decoding of FIX 4.4 messages.

The parser supports `ExecutionReport` (`35=8`). When `fix::decode` encounters another `MsgType`, it returns `UnsupportedMsgType` and reports the full message length in `bytes_consumed`.

The decoder handles a limited subset of FIX tags for `ExecutionReport`. The supported tags are listed in the `fix::tag` namespace in [include/fix/types.hpp](include/fix/types.hpp). The decoder skips well-formed fields with unknown tags when populating the result. Their bytes still count toward `BodyLength` and `CheckSum`.

## About the FIX 4.4 Protocol

**FIX (Financial Information eXchange)** is a text-based tag-value protocol widely used in electronic trading. Each message is a sequence of ASCII `tag=value` fields separated by the **SOH** byte (`0x01`, shown below as `|`). The message is divided into three mandatory parts:

- **Header:** always begins with `8=FIX.4.4` (`BeginString`), followed by `9=<length>` (`BodyLength`) and `35=<type>` (`MsgType`, e.g., `8` for `ExecutionReport`).
- **Body:** order/execution fields such as `49` (`SenderCompID`), `56` (`TargetCompID`), `34` (`MsgSeqNum`), `37` (`OrderID`), `17` (`ExecID`), `150` (`ExecType`), `39` (`OrdStatus`), `55` (`Symbol`), `54` (`Side`), `44` (`Price`), `38` (`OrderQty`).
- **Trailer:** ends with `10=<checksum>` (`CheckSum`), a 3-digit zero-padded sum of all preceding bytes modulo 256.

Example:

```text
8=FIX.4.4|9=170|35=8|49=BROKER|56=CLIENT|34=7|52=20261129-09:00:00.000|37=ORD-2001|11=CL-77|17=EXEC-9|150=0|39=0|55=GAZP|54=2|40=2|44=163.25|38=500|151=500|14=0|6=0|60=20261129-09:00:00|10=092|
```

In this message, `9=170` covers the 170-byte body starting at `35=8|`, `55=GAZP` / `54=2` / `44=163.25` / `38=500` describe a Sell limit order for 500 shares of `GAZP` at `163.25` (`150=0`, `39=0` = New), and `10=092` is the byte checksum modulo 256.

## Usage Example

`fix::decode` reads from a `std::string_view` byte stream and returns a `fix::ParseResult { bytes_consumed, status }`. Prices and quantities are scaled by `fix::kDecimalScale` ($10^8$), and string fields in `fix::ExecutionReport` are non-owning `std::string_view`s pointing into the input buffer.

```cpp
#include <fix/fix.hpp>

#include <iostream>
#include <string_view>

int main() {
    // Raw FIX stream. Can contain multiple or partial messages.
    constexpr std::string_view kStream =
        "8=FIX.4.4\x01"
        "9=170\x01"
        "35=8\x01"
        "49=BROKER\x01"
        "56=CLIENT\x01"
        "34=7\x01"
        "52=20261129-09:00:00.000\x01"
        "37=ORD-2001\x01"
        "11=CL-77\x01"
        "17=EXEC-9\x01"
        "150=0\x01"
        "39=0\x01"
        "55=GAZP\x01"
        "54=2\x01"
        "40=2\x01"
        "44=163.25\x01"
        "38=500\x01"
        "151=500\x01"
        "14=0\x01"
        "6=0\x01"
        "60=20261129-09:00:00\x01"
        "10=092\x01";

    std::string_view remaining = kStream;
    fix::ExecutionReport report{};

    while (!remaining.empty()) {
        const fix::ParseResult res = fix::decode(remaining, report);

        if (res.status == fix::ParseStatus::NeedMoreData) {
            // Wait for more bytes from the socket/file and append before retrying.
            break;
        }

        if (res.status == fix::ParseStatus::Ok) {
            std::cout << "Order " << report.order_id
                      << " | Symbol: " << report.symbol
                      << " | Side: " << report.side
                      << " | Price (scaled): " << report.price
                      << " | Qty: " << (report.order_qty / fix::kDecimalScale)
                      << "\n";
        } else {
            std::cerr << "Parse error, skipping " << res.bytes_consumed << " bytes\n";
        }

        remaining.remove_prefix(res.bytes_consumed);
    }

    return 0;
}
```

To use the library in your own CMake project:

```cmake
add_subdirectory(FIX-4.4-parser)
target_link_libraries(your_target PRIVATE fix::fix)
```

## Building & Testing

[Test documentation](tests/README.md)
