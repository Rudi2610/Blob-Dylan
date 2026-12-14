# Blob Dylan

8K intro for MS-DOS, 3dfx Voodoo 1/2 and AdLib, by Darklite.
Released at Inércia 2026. Code by Rudi, music by Response.

- Pouët: https://www.pouet.net/prod.php?which=107473
- Video: https://youtu.be/du7TFrkRXwY

## Downloads

See [Releases](../../releases):

- **v1.1, fixed version**: runs in 86Box (Voodoo 1 and 2) and DOSBox-X. Includes the source.
- **v1.0, party version**: runs in DOSBox-X only.

## Running it

- Pure MS-DOS in real mode (no EMM386), A20 on, a 3dfx Voodoo 1 or 2, and an AdLib/OPL2 at 388h.
- **86Box:** turn the Voodoo recompiler off and use 2 render threads, or the iterated alpha goes black.
- **DOSBox-X:** the settings are in BLOBDYLN.TXT.
- **Real card:** PLL/DAC init is still missing, so try running a Glide program first. The clocks stay set after it.

## Building

The source is in the `SOURCE` folder, plain [FASM](https://flatassembler.net/) (Flat Assembler). Build it there:

    fasm blobdyln.asm blobdyln.com

The intro is packed by a context mixing packer written as FASM macros, so the build takes 10-15 seconds.

## Help wanted

Got a real Voodoo 1 or 2? Testers and coders are very welcome:

- **Test reports:** open an [issue](../../issues) with your card, motherboard, CPU and what you saw (a photo or video helps).
- **Code:** pull requests for a minimal PLL/DAC init that fits the 8k budget are welcome.
- **Chat:** see [Discussions](../../discussions), or the [Pouët thread](https://www.pouet.net/topic.php?which=13134).
