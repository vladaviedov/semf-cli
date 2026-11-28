# semf-cli

## Requirements

- C99-capable tool chain.
- GNU make.
- `gzip` (for `make install`).

## Build
```
make
```

### Development

- `make release` - Build release binary (same as `make`).
- `make debug` - Build debug binary.
- `make clean` - Remove build files.
- `make checkformat` - Check for code formatting errors.
- `make format` - Reformat the code.

<!--
### Configuration

|Macro|Description|Default|
|---|---|---|
-->

## Install

`make install` will install the program using in the `/usr/` prefix.
If you wish to change the install location pass a custom `PREFIX` to
`make install`

## Usage

```
Usage: semf-cli [options] <command> <file>

Commands:
      sign - sign media file
    verify - verify media file signature
     strip - remove media file signature

Options:
   -h - show usage information
   -v - show program version
   -k - select signing key (only effective for sign)
```
