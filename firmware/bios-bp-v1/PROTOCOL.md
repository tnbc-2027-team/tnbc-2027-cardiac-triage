# BIOS monitor UART protocol

**9600 baud, 8N1.** Sent on the board's Tx pad, which idles at about 3.3 V.

Every message starts with `FD FD` and ends with `0D 0A`.

| Bytes (hex) | Meaning | How sure |
|---|---|---|
| `FD FD FB hi lo 0D 0A` | Live cuff pressure in mmHg = `hi` × 256 + `lo`. About 4 per second. | Confirmed below 256 mmHg. `hi` has only been seen as 0. |
| `FD FD FC sys dia pulse 0D 0A` | Final result, one byte each. Sent 3 times. | Confirmed against the monitor's screen |
| Error messages | Unknown | Not captured yet |

Example: `FD FD FC 78 50 4B 0D 0A` = 120 / 80 mmHg, pulse 75.

## Writing a parser

- Use the third byte to know the message length. Don't stop at the first `0D` or `0A`, because those can also be real values (13 and 10).
- Treat the three repeated results as one reading.
- If pressure messages stop and no result comes, treat the reading as failed. Never show the previous result as the new one.

## Still unknown

- What error messages (such as the E-1 on the screen) look like
- Whether the Rx pad accepts commands, for example to start a reading
- What the BT pad does. It measured 0 V, as did Rx and Vcc.
