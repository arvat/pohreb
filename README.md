# Beshi

A small inventory manager for Linux with the look of Windows 3.11. *Beshi* is how "beci", the cellar, sounds in everyday Moldovan speech: the place where a household keeps its wine, jars and supplies.

It is one C++ file, runs on the X Window System, and keeps all your data in one plain text file. It works for a home, a workshop or a small shop.

![Beshi](beshi-preview.png)

## Features

- Items with category, location, unit, minimum stock, price and code
- Goods in and goods out, with a full history and running stock
- A shopping list of everything below its minimum, with the estimated cost
- Stock count: type what you really have, and Beshi corrects the differences
- Stock value by category and by location, as a report and a graph
- Import and export as CSV, for LibreOffice Calc or Excel
- Search that ignores Romanian diacritics: `feteasca` finds `Fetească`
- English, Romanian and Russian interface

## Build

Tested on Ubuntu 24.04.

```bash
sudo apt install g++ libfltk1.3-dev
g++ -O2 beshi.cpp -o beshi $(fltk-config --cxxflags --ldflags)
```

## Run

```bash
./beshi                    # uses ~/beshi/beshi.txt
./beshi path/to/file.txt   # uses your own file
```

If the file does not exist, Beshi creates it.

## Data file

One record per line, with fields separated by `|`:

```
ITEM | Vin de casă | Vin | Beci | l | 50 | 25.00 | | butoi de stejar
MOVE | 2026-10-05 | Vin de casă | count | 180 | | recolta nouă
MOVE | 2026-11-20 | Vin de casă | out | 45 | |
```

- `ITEM`: name, category, location, unit, minimum, price, code, note
- `MOVE`: date, item, type, quantity, from / to, note

The type is `in`, `out` or `count`. A `count` sets the stock to the counted quantity.

Every change is saved at once, and the previous version is kept next to it with `.bak` added to the name. You can edit the file by hand; then choose **File > Reload from disk**.

## Import and export

Use the **File** menu. Export writes the items or the movements to a CSV file. Import reads either kind and shows what will change before it saves anything.

- The first line must have column titles, in English, Romanian or Russian. Only `Item` is required for items.
- Items: `Item`, `Category`, `Location`, `Quantity`, `Unit`, `Minimum`, `Price`, `Code`, `Note`
- Movements: `Date`, `Item`, `Type`, `Quantity`, `From / to`, `Note`
- Known items are updated and new ones are added. Nothing is deleted.
- The file must be in UTF-8, separated by commas, semicolons or tabs.

## Limitations

- One price per item, with no purchase price history and no currency symbol
- Quantities have at most 2 decimal places
- No barcode scanner support and no printing

## Author

Arvat Vladimir
