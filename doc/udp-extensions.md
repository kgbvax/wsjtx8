# UDP extension messages

This fork of WSJT-X adds six messages to the WSJT-X UDP message protocol. An automation client, for example 75auto, uses them to start a CQ, to turn transmit on and off, to set the Tx offset, to end the QSO with one station, and to set a temporary station callsign. Stock WSJT-X has no UDP message for these actions.

This document is for the writers of clients. `Network/NetworkMessage.hpp` is the reference for the wire format. `Network/udp-extensions-plan.md` holds the design notes and the findings from the source code.

## Overview

| Type | Name | Direction | Fields after the Id | Extension name |
|---|---|---|---|---|
| 50 | Extensions | Out | Version (quint32), Names (utf8) | none |
| 51 | Enable Tx | In | Enable (bool) | `tx-enable` |
| 52 | Start CQ | In | Modifier (utf8) | `cq` |
| 53 | Set Tx Offset | In | Offset (quint32, Hz) | `set-tx-df` |
| 54 | Drop QSO | In | Call (utf8), Keep Tx (bool) | `drop-qso` |
| 55 | Set My Call | In | Call (utf8) | `set-my-call` |

"Out" means that WSJT-X sends the message. "In" means that WSJT-X receives the message from a client.

The extension contract has the version 1. The type numbers are final. Drop QSO and Set My Call came later than the other four messages. A client finds them by their names in the announcement, not by the version.

## Message numbers

The stock protocol uses the types 0 to 16. The extensions use fixed numbers from 50. If upstream WSJT-X adds new types, the new types get the next free number after 16. Thus they cannot collide with the extensions.

WSJT-X accepts the stock types and the types 50 to 55. It treats every other type as unrecognized and ignores it. This is the same as in stock WSJT-X.

## Wire format

The extension messages use the same framing as the stock messages. Each message starts with this header:

1. The magic number `0xadbccbda`, as a quint32.
2. The schema number, as a quint32. Use schema 3.
3. The message type, as a quint32.
4. The Id of the WSJT-X instance, as utf8.

All numbers are big endian. A utf8 field is a quint32 length, followed by that number of bytes. The field has no terminator. A bool field is one byte, `0x00` for false and `0x01` for true. Every field type of the extensions is already in use in the stock protocol.

WSJT-X does not compare the Id of an incoming message with its own Id. The stock messages behave the same way. Use the Id from the Heartbeat of the instance that you control.

If an incoming message is shorter than its fields, WSJT-X ignores the message.

## The "Accept UDP requests" option

The operator sets "Accept UDP requests" in Settings, on the Reporting tab. The default is off.

While the option is off, WSJT-X ignores all incoming messages, the extensions included. It also does not send the Extensions message. A patched WSJT-X with the option off thus sends the same datagrams as stock WSJT-X.

WSJT-X does not report the state of this option. If a client sends a message and nothing changes, examine this option first.

## Reply to a filtered decode

This fork changes one behavior of the stock message Reply (4). The message has the same fields.

If a Reply describes a prior decode, WSJT-X acts on it. Stock WSJT-X looks for that decode only in the Band Activity window. The "CQ only" filter keeps every line without a CQ out of that window, but WSJT-X still sends the line to the clients. With "CQ only" on, a Reply to a station that calls you ("DC2W UA1AQC KO59") thus has no effect. WSJT-X does not tell the client.

This fork also keeps the last 1000 decode lines that it sent to the clients as Decode messages. If the Band Activity window does not have the line of a Reply, WSJT-X looks in these lines. A Reply to each decode that a client received thus works, whatever the display filters hide. `Network/SentDecodes.hpp` holds the list.

The other filters, for example the blacklist, Hide B4, and the continent filters, also keep the decode from the clients. A client cannot reply to such a decode, because it never receives it.

## Extensions (50, out)

WSJT-X sends this message directly after each Heartbeat. A Heartbeat goes out every 15 seconds and when the network connection starts.

| Field | Type | Value |
|---|---|---|
| Version | quint32 | The version of the extension contract, now 1. |
| Names | utf8 | A comma-separated list of the supported extensions, now `tx-enable,cq,set-tx-df,drop-qso,set-my-call`. |

A client uses this message to find out whether the WSJT-X instance is patched. Stock WSJT-X never sends type 50. If a client receives a Heartbeat but no Extensions message, the instance is stock WSJT-X, or "Accept UDP requests" is off.

A client must ignore a name that it does not know. A later version of the patch can add names.

## Enable Tx (51, in)

| Field | Type | Value |
|---|---|---|
| Enable | bool | The new state of the "Enable Tx" button. |

WSJT-X sets the "Enable Tx" button to the value of Enable. The effect is the same as a click on the button by the operator. If the button already has that state, nothing changes.

The next Status message shows the new state in its "Tx Enabled" field.

## Start CQ (52, in)

| Field | Type | Value |
|---|---|---|
| Modifier | utf8 | The word of a directed CQ, for example `DX` or `EU`. Empty for a plain CQ. |

WSJT-X removes the spaces at the start and end of the modifier and changes it to upper case. The modifier must then follow the rule of the Tx6 field: 1 to 4 letters, or 1 to 3 digits. If the modifier is not valid, WSJT-X ignores the message.

If the modifier is valid, WSJT-X does these steps:

1. It sets the CQ word, for example `CQ DX`, or `CQ` for an empty modifier.
2. It generates the standard messages.
3. It selects the CQ message (Tx6), as a click on the Tx6 button does.
4. It turns "Enable Tx" on. It also does this step when "Enable Tx" is already on.

A transmission in progress continues to its end. WSJT-X does not restart it with the CQ. The CQ goes out in the next transmit period of the period parity that the operator selected.

Start CQ does not change the Tx offset. It does not reset the Tx watchdog.

In the special operating modes Fox and Hound, WSJT-X ignores Start CQ. A Fox uses its own sequencer, and a Hound does not call CQ.

The "CQ: Max dB" selector and the other CQ selectors answer a caller only while "Enable Tx" is on and the last transmission was a CQ. `Network/udp-extensions-plan.md` describes how "CQ: Max dB" selects a caller.

## Set Tx Offset (53, in)

| Field | Type | Value |
|---|---|---|
| Offset | quint32 | The new Tx audio offset in Hz. |

If the offset is less than 200 Hz or more than 3000 Hz, WSJT-X ignores the message. The Tx offset then does not change.

If the offset is in this range, WSJT-X sets the Tx frequency control to the offset. The effect is the same as a change of the control by the operator. "Hold Tx Freq" does not change. The message does not reset the Tx watchdog.

If the offset changed, WSJT-X sends a Status message with the new "Tx DF" at once. If the new offset is equal to the current offset, WSJT-X sends no new Status. Thus, before a client waits for a Status, it must compare the requested offset with the "Tx DF" of the last Status.

In FT8 and FT4, a transmission in progress keeps the offset that it started with. The new offset applies to the next transmission. FT8 with the x2 or x4 tone spacing option, and the older modes, change the frequency during the transmission.

In two cases, WSJT-X forces a different offset. The Status then shows the forced value, not the requested value:

1. In SuperFox Fox mode, WSJT-X sets the offset to 750 Hz.
2. On 60 m, if the own call sign starts with G, M, or 2, WSJT-X lowers the offset so that the signal stays below 5358 kHz. WSJT-X also shows a message box.

## Drop QSO (54, in)

| Field | Type | Value |
|---|---|---|
| Call | utf8 | The DX call of the QSO to end. |
| Keep Tx | bool | True: "Enable Tx" keeps its state. False: "Enable Tx" goes off. |

The message ends the QSO with one station, but it does not end the auto sequence of a CQ run. The Stop button and Halt Tx end both.

WSJT-X ignores the message in these cases:

1. The DX call field is not Call. The compare ignores case. Thus a late message cannot end a QSO with another station.
2. WSJT-X is in Fox mode or in Hound mode.

Otherwise WSJT-X does these steps:

1. If WSJT-X transmits, it stops the transmission at once. No new transmission starts in the rest of this period, so no late CQ goes out in it.
2. It clears the DX call, the DX grid, the reports, and the start time of the QSO. It generates the standard messages without a DX call. It resets the values of the CQ selector, for example the best signal of "CQ: Max dB".
3. It selects the CQ message (Tx6). The word of a directed CQ stays.
4. If Keep Tx is true, "Enable Tx" keeps its state. If it is on, the CQ goes out in the next Tx period of the selected period parity, and the CQ selector answers the next caller. If Keep Tx is false, "Enable Tx" goes off.
5. It sends a Status message at once.

The message does not reset the Tx watchdog, and the Tx offset does not change.

## Set My Call (55, in)

| Field | Type | Value |
|---|---|---|
| Call | utf8 | The temporary station callsign. Empty to clear it. |

The message sets a temporary station callsign for this run of WSJT-X. The Location message (11) sets a temporary grid in the same way. WSJT-X does not save the temporary callsign. After a restart, WSJT-X uses the callsign from the Settings dialog again.

The temporary callsign is for an antenna A/B test that uses two callsigns. PSKReporter suppresses a repeat report of the same callsign from one receiver for about 20 minutes. A second callsign, for example `DL9ET/P` or the callsign of a second licence such as `DC2W`, thus gives new reports for each antenna.

WSJT-X ignores the message in these cases:

1. WSJT-X transmits or tunes. This starts when the PTT goes on, because WSJT-X reads the Tx message text then.
2. "Enable Tx" is on and the station is not in a CQ run. A CQ run means that Tx6 (the CQ) is the selected Tx message and no QSO is in progress. In a QSO, all messages to the partner keep one callsign.
3. A special operating activity is selected in Settings, for example Fox, Hound, or a contest.
4. Call is not a callsign. A callsign has 1 to 3 parts of letters and digits, separated by `/`. It has 3 to 15 characters in all, with at least one digit and one letter. The compare ignores case.

WSJT-X accepts any callsign, also one with another base callsign than the configured callsign. For the configured callsign `DL9ET`, WSJT-X accepts for example `DL9ET/P`, `DL9ET/QRP`, `PA/DL9ET` and `DC2W`. It ignores for example `DL9ET/`, `DL9ET//P`, `PA/DL9ET/P/A` and `DL9 ET`. The program that sends the message decides which callsigns it uses. For example, 75auto sends only the callsigns in its `[remote] my_calls` list.

`/P` and `/R` are standard suffixes of the 77-bit messages (FT8, FT4 and others). Every other suffix, and every prefix, makes a nonstandard callsign. The 77-bit messages send a nonstandard callsign in full in a CQ, without the grid, and as a hash in the messages of a QSO, for example `<DL9ET/A> K1ABC -10`. WSJT-X then behaves as when the operator sets that callsign in the Settings dialog. The decoder calculates the hash of the new callsign at the next decode, so replies to the hash show the full callsign.

An empty Call, or a Call equal to the configured callsign, clears the temporary callsign.

If the callsign in use changes, WSJT-X does these steps:

1. It calculates the base callsign and the CW ID again, and enables or disables Tx1, as for a new callsign in the Settings dialog.
2. It generates the standard messages, Tx5 and Tx6 included. The selected Tx message does not change. In a CQ run with "Enable Tx" on, the next CQ thus goes out with the new callsign, and "Enable Tx" stays on. A client that changes the callsign between two CQs of a run therefore does not have to stop the run.
3. While a temporary callsign is set, the status bar shows `Call override: <call>`.

WSJT-X sends a Status message at once. It also sends it when it ignores the message, or when the callsign does not change. The "DE call" field of this Status always gives the callsign in use. Thus a client sends Set My Call and then waits for a Status with the requested DE call.

The PSKReporter receiver callsign stays the configured callsign. The spots of other stations that WSJT-X sends to PSKReporter thus do not change.

When the operator accepts the Settings dialog with OK, WSJT-X clears the temporary callsign. The Settings dialog always shows the configured callsign.

### Test Set My Call by hand

Do this test with a configured callsign of `DL9ET`. WSJT-X is a UDP client. It sends to the UDP server port, 2237 by default, and receives on its own random port. Thus you cannot send a message to port 2237. The script `tests/udp_set_my_call.py` takes the place of the server. It waits for a Heartbeat and sends Set My Call to the sender of that Heartbeat. Then it prints the DE call of each Status that follows. The script needs Python 3 and no other packages.

Before the test, stop every other program that uses the UDP server port, for example 75auto, JTAlert, or GridTracker. Run the script on the computer that the UDP server address in Settings names.

1. In Settings, on the Reporting tab, set "Accept UDP requests" on.
2. Set "Enable Tx" off and make sure that WSJT-X does not transmit.
3. Run `python3 tests/udp_set_my_call.py DL9ET/P`. The script waits up to 15 seconds for the next Heartbeat.
4. Make sure that the next Status message has the DE call `DL9ET/P`.
5. Make sure that the Tx6 message is `CQ DL9ET/P JO32`, or the CQ with your grid. With `DL9ET/A`, the Tx6 message is `CQ DL9ET/A` without the grid, and the messages to a DX call show `<...>` around one of the callsigns.
6. Make sure that the status bar shows `Call override: DL9ET/P`.
7. Open Settings. Make sure that the callsign field shows `DL9ET`. Click Cancel.
8. Call CQ with "Enable Tx" on. In a receive period, run the script with the call `DL9ET`. Make sure that the Status has the DE call `DL9ET`, that "Enable Tx" stays on, and that the next CQ is `CQ DL9ET <grid>`. Then double-click a decode to start a QSO, and run the script with the call `DL9ET/P` in a receive period. Make sure that the Status still has the DE call `DL9ET`, because WSJT-X ignores the message in a QSO.
9. Set "Enable Tx" off. Run the script with the call `DL9ET//P`, which is not a callsign. Make sure that the Status still has the DE call `DL9ET/P`. Then run the script with the call `DL9ET/A`, and make sure that the DE call is `DL9ET/A`.
10. Restart WSJT-X. Make sure that the DE call is `DL9ET` and that the status bar shows no override.

You can also run the script with an empty call (`""`), or open Settings and click OK. Both clear the temporary callsign.

## Example datagrams

These examples use the Id `WSJT-X` and schema 3. The bytes are in hexadecimal.

Enable Tx with Enable set to true:

```text
ad bc cb da  00 00 00 03  00 00 00 33
00 00 00 06  57 53 4a 54 2d 58
01
```

Start CQ with the modifier `DX`:

```text
ad bc cb da  00 00 00 03  00 00 00 34
00 00 00 06  57 53 4a 54 2d 58
00 00 00 02  44 58
```

Set Tx Offset with the offset 1500 Hz:

```text
ad bc cb da  00 00 00 03  00 00 00 35
00 00 00 06  57 53 4a 54 2d 58
00 00 05 dc
```

Drop QSO for K1ABC with Keep Tx set to true:

```text
ad bc cb da  00 00 00 03  00 00 00 36
00 00 00 06  57 53 4a 54 2d 58
00 00 00 05  4b 31 41 42 43
01
```

Set My Call with DL9ET/P:

```text
ad bc cb da  00 00 00 03  00 00 00 37
00 00 00 06  57 53 4a 54 2d 58
00 00 00 07  44 4c 39 45 54 2f 50
```

Set My Call with an empty call, which clears the temporary callsign:

```text
ad bc cb da  00 00 00 03  00 00 00 37
00 00 00 06  57 53 4a 54 2d 58
00 00 00 00
```

## Tests

`tests/test_message_client_extensions.cpp` is a Qt test. It talks to a `MessageClient` over the loop-back interface. It makes sure that the type numbers are correct, that the announcement follows the Heartbeat, and that the client ignores the extensions while "Accept UDP requests" is off.

`tests/test_sent_decodes.cpp` is a Qt test of the list of sent decodes. It makes sure that the line of a Reply matches a sent decode only when all fields match, also with AP information. It also makes sure that a full list drops its oldest line.
