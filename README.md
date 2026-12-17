# RAID Simulator

A RAID 5 disk simulator written in C. It splits the contents of a regular disk across N simulated disks, using block-level striping with rotating parity.

## Build

```sh
cd src
make
```

Requires `gcc` and `make`. Run `make clean` to remove the binary.

## Usage

```sh
./raid5 B J input K disk0 ... diskN-1
```

| Argument | Description |
| --- | --- |
| `B` | Block size in bytes |
| `J` | Size of the regular disk in bytes |
| `input` | File holding the regular disk's contents as hex text |
| `K` | Size of each RAID disk in bytes |
| `disk0 ... diskN-1` | Output files, one per RAID disk |

The number of disks is set by how many output files you pass. RAID 5 needs at least 3, but the program does not enforce this.

Disk files are hex text, two characters per byte. Non-hex characters in the input, such as newlines, are skipped. Existing output files are overwritten.

## Example

Split a 24-byte disk into four 8-byte disks with 2-byte blocks:

```sh
echo 000102030405060708090a0b0c0d0e0f1011121314151617 > input.hex
./raid5 2 24 input.hex 8 d0 d1 d2 d3
```

Output:

```
d0: 0001080910111011
d1: 02030a0b12131213
d2: 040504050c0d1415
d3: 060706070e0f1617
```

## Layout

Parity starts on the last disk and moves one disk to the left each stripe. Data blocks begin on the disk after parity and wrap around. With four disks:

| Stripe | Disk 0 | Disk 1 | Disk 2 | Disk 3 |
| --- | --- | --- | --- | --- |
| 0 | 0 | 1 | 2 | P0 |
| 1 | 4 | 5 | P1 | 3 |
| 2 | 8 | P2 | 6 | 7 |
| 3 | P3 | 9 | 10 | 11 |

Each parity block is the XOR of the data blocks in its stripe, so any single lost disk can be rebuilt from the others.

- Each disk holds `K / B` blocks, rounded down.
- If the input is shorter than the RAID capacity, the rest is filled with zeros.
- If it is longer, the extra data is not written.
