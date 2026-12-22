# Pohreb

A small inventory manager for Linux with the look of Windows 3.11. *Pohreb* is a word for a cellar, related to Ukrainian *погріб* and Russian *погреб*: the place where a household keeps its wine, jars and supplies.

It is one C++ file, runs on the X Window System, and keeps all your data in one plain text file. It works for a home, a workshop or a small shop.

![Pohreb](pohreb-preview.png)

## How to compile and run

Tested on Ubuntu 24.04.

**1. Install the compiler and the FLTK library**

```bash
sudo apt update
sudo apt install g++ make libfltk1.3-dev
```

**2. Go to the folder with `pohreb.cpp` and compile**

```bash
make
```

Or without `make`:

```bash
g++ -O2 pohreb.cpp -o pohreb $(fltk-config --cxxflags --ldflags)
```

**3. Run**

```bash
./pohreb                    # uses ~/pohreb/pohreb.txt
./pohreb path/to/file.txt   # uses your own file
```

If the data file does not exist, Pohreb creates it.

**Optional:** `make install` copies the program to `~/.local/bin`, so you can start it with `pohreb` from any folder. You may need to log out and in once.

**If it does not compile**

- `fltk-config: command not found` or `FL/Fl.H: No such file`: step 1 is missing.
- `undefined reference to Fl...`: the `$(fltk-config ...)` part must come after `pohreb.cpp`.

## Features

- Items with category, location, unit, minimum stock, price and code
- Goods in and goods out, with a full history and running stock
- A shopping list of everything below its minimum, with the estimated cost
- Stock count: type what you really have, and Pohreb corrects the differences
- Stock value by category and by location, as a report and a graph
- Import and export as CSV, for LibreOffice Calc or Excel
- Search that ignores Romanian diacritics: `feteasca` finds `Fetească`
- English, Romanian and Russian interface
- Eight classic looks in the **Look** menu: Windows 3.11, Windows 95, Windows XP, Mac System 7, NeXTSTEP, KDE 2, GNOME 1 and CDE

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

## Looks

![The eight looks](pohreb-looks.png)

An experiment: every look is drawn by code, from memory, without original artwork. The names belong to their owners; Pohreb is not connected with them.

## Author

Arvat Vladimir
