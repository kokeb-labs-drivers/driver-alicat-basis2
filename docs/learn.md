---
description: Start here to learn how driver-alicat-basis2 works, from the chip to your code, one step at a time.
---

# Learn the BASIS 2 driver

Start here: what the BASIS 2 does, how the driver is built, one call followed step by step, and the pages to read next.

## The chip in one paragraph

<!-- generated: chip-summary -->
The **BASIS 2** is a family of gas mass flow meters (B series) and controllers (BC series): it reports the flow,
temperature and total of nine gases, and a controller sets the flow with its own valve (Introduction, [p.
3](https://documents.alicat.com/manuals/DOC-MANUAL-BASIS2.pdf#page=3)).
<!-- /generated -->

<!-- figure: chip-hero -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/chip-hero.dark.svg">
  <img src="diagrams/chip-hero.svg"
    alt="Overview of the BASIS 2, a family of gas mass flow meters (B series) and controllers (BC series): it
    reports the flow, temperature and total of nine gases, and a controller sets the flow with its own
    valve. A MCU talks to it over RS-232 or RS-485; it drives Valve; it reads back Gas flow, Gas
    temperature. Headline figures: 12 to 24 V supply on pin 4 only; 1000:1 turndown, 0.1 to 100 % of
    full scale; 9 gases selectable, stored in the instrument; 176 Hz digital update rate at best.">
</picture>
<!-- /figure -->

[More about the chip](index.md){ .md-button }

## How the driver is built

The driver is three layers, and only one of them is yours. The driver core knows the BASIS 2: its registers, its timing
and its checks. The port contract names the few functions it needs from your board, and your port class supplies them
with your MCU's SDK. The core never calls an SDK itself, so the same code runs on any MCU and on your computer, where
the tests run against a model of the BASIS 2.

<!-- figure: driver-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/driver-layers.dark.svg">
  <img src="diagrams/driver-layers.svg"
    alt="Layer diagram: your application calls the Basis2 core, which sends register reads and writes through
    the UART port contract to the port class you write, which drives the chip; the core and the contract
    are the same on every MCU.">
</picture>
<!-- /figure -->

[Read the architecture](architecture.md){ .md-button }

## Follow one call

One ReadFlow call: the device class builds the request, the bus layer waits for silence, writes it through your port and
reads until a carriage return, and the reply is checked and decoded into a flow value. Open **Step through this figure**
under the drawing to follow it one message at a time; the participant each step involves lights up.

<!-- figure: one-call-through-the-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/one-call-through-the-layers.dark.svg">
  <img src="diagrams/one-call-through-the-layers.svg"
    alt="One ReadFlow call: the device class builds the request, the bus layer waits for silence, writes it
    through your port and reads until a carriage return, and the reply is checked and decoded into a
    flow value.">
</picture>
<!-- /figure -->

## A reading path

Read these in order the first time; each one builds on the one before.

<div class="kb-steps" markdown>

1. **Run it.** [Quickstart](quickstart.md) builds the host example on your computer and shows what a working start looks
   like, before you wire anything.
2. **Wire the chip.** [Hardware](hardware.md) has the pins, the reference circuit and the parts, each tied to the
   datasheet.
3. **See the bytes.** [On the bus](bus.md) shows the frames the driver sends and the timing the chip needs.
4. **Understand the layers.** [Architecture](architecture.md) maps each layer to its files and explains the design
   choices.
5. **Know your part.** [Contract](contract.md) lists exactly what your port must do, and what the driver promises in
   return.
6. **Write your port.** [Porting](porting.md) walks through a port for your MCU and how to check it.
7. **Use the API.** [API guide](api-guide.md) shows the calls for each task, with code that compiles.
8. **Fix what goes wrong.** [Troubleshooting](troubleshooting.md) goes from symptom to cause, cheapest check first.
9. **Know the limits.** [Safety](safety.md) says what this driver can do to the physical world and what stays your job.

</div>

## How far it has been checked

<span class="kb-badge kb-badge--amber">H0</span>

Level H0: tested against a model of the BASIS 2 written from its datasheet, not yet checked on a real chip. The
[hardware validation levels](https://kokeb-labs.github.io/principles/#hardware-validation-levels) explain what moves a
driver to the next level.

## Words this site uses

Type a word to filter the list. The [Kokeb Labs glossary](https://kokeb-labs.github.io/learn/glossary/) has the rest.

<div class="kb-filter" data-label="Filter the words" data-placeholder="a word, such as port" markdown>

Config
:   The settings the driver applies to the chip when it starts.

Host model
:   Code that behaves like the BASIS 2, written from the datasheet, so the tests run on a computer with no hardware.

Modbus RTU
:   A request and reply protocol over a serial line: the host asks one device at a time by its address.

Port
:   Your class that moves bytes for the driver on your MCU. It is the only part of a driver-alicat-basis2 build that
    calls your SDK.

Port contract
:   The functions your port must have. The compiler checks them, so a missing or wrong one is a build error, not a fault
    on the bench.

Register
:   A numbered location inside the chip that holds a setting or a result. The driver reads and writes them for you.

Release candidate
:   A version tagged before its release. It becomes the release once it has been checked on real hardware.

Result
:   What every driver call returns: the value, or an error code that says what went wrong. The driver never throws.

UART
:   A serial line that sends bytes one after another at an agreed speed, with no shared clock.

</div>

## Where it fits

driver-alicat-basis2 is one of the Kokeb Labs chip drivers. [How the system fits
together](https://kokeb-labs.github.io/learn/system/) shows where drivers sit between your firmware, kb-core and the MCU
ports.
