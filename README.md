# moi-pdf

Generate paginated PDF reports and invoices from moi with an embedded font and selectable English and Persian text.

**0.4.0** for moi 2.0.0-beta.1 · [API reference](https://moi-meta.github.io/moi/v2.0.0-beta.1/#moi-pdf@0.4.0) · [Registry](https://moi-meta.github.io/moi-registry/?package=moi-pdf@0.4.0) · [For moi 1.1](https://github.com/moi-meta/moi-pdf/tree/v0.3.0)

Write printable A4 reports and invoices from [moi](https://github.com/moi-meta/moi) without a browser or printing service. Install with `moi add moi-pdf@0.4.0` on SDK 2.0.0-beta.1.

```scheme
(import
  moi-pdf:pdf
  moi-pdf/bundled:fonts)

(def font (fonts/load-font))
(def rows '(("ولتاژ ورودی" "12.5 V") ("جریان" "2 mA")))
(defn next-row []
  (and (pair? rows)
    (let [row (car rows)]
      (set! rows (cdr rows))
      row)))
(defn write-invoice [out]
  (pdf/write-report out font "گزارش" '("نوع" "Value") next-row))
```

## Document contract

Call `write-invoice` once with a fresh, empty binary port. The caller owns the port. Load the font once before starting an export. Keep the document generation and file writes off the UI thread. The row procedure supplies a list of strings, the symbol `page-break` to start the next row on another page or EOF / `#f` to finish. An optional sixth argument to `write-report` checks cancellation before pulling each row. It returns a page count on success. Write to a temporary file and discard it after any failure. A partial stream is not a valid document.

- One through six equal columns. The title and headings repeat every 25 rows. Empty input produces one page. Empty or trailing manual breaks produce no additional pages.
- Each label is a single line of up to 256 characters. A row must match its headings. Text shrinks down to eight points and raises if it would still overflow. Use `text-width` to measure a label in points. The report stops at 512 pages. Only one page, font maps and the bounded cross-reference table stay in the writer. An in-memory destination still holds the whole document.
- [Vazirmatn Regular 33.003](https://github.com/rastikerdar/vazirmatn/tree/v33.003) is embedded once, unmodified. The document uses selectable text and a ToUnicode map. Contextual Persian forms are selected by adjacent joining types. The supported alphabet covers English, unvocalized Persian, ZWNJ, digits, common punctuation and measurement symbols. The writer handles short RTL and LTR runs. Mixed-direction punctuation, copy order and spacing depend on the viewer. Use separate columns for different scripts. This first version has no general bidi paragraph layout, combining marks, emoji, other fonts, tagged PDF accessibility tree or OS print dialog. Unsupported characters raise.
- Code is MIT licensed. The included font is under [SIL OFL 1.1](OFL.txt). Both notices travel in [LICENSE](LICENSE). Keep them with redistributions. The original font is at [the upstream release](https://github.com/rastikerdar/vazirmatn/blob/v33.003/fonts/ttf/Vazirmatn-Regular.ttf).

## Font and extraction checks

[tools/metrics.c](tools/metrics.c) generates the table once using HarfBuzz 8.3.0 and ICU 74.2. The app uses portable Scheme and the two assets. To reproduce and inspect the sample on Ubuntu 24.04 with the development libraries and Poppler tools installed, run the following from the package.

```sh
mkdir -p out
cc -std=c11 -O2 -Wall -Wextra -o out/metrics tools/metrics.c $(pkg-config --cflags --libs harfbuzz icu-uc)
out/metrics assets/vazirmatn.ttf assets/metrics.bin
scheme --libdirs src --script tests/sample.ss
pdfinfo out/report.pdf
pdffonts out/report.pdf
pdftotext -layout out/report.pdf out/report.txt
scheme --script tests/extract.ss
```

## Build and test

From this checkout beside the moi SDK, run the host suite with threaded Chez 10.4.1.

```sh
scheme --libdirs "src:../moi/scheme" --script tests/check.ss
```

On Windows use `;` between paths. From the SDK run `moi test --suite package-probe --source ../moi-pdf` to build a fresh ZIP and run the release fixture on the desktop. Add `--target x86_64 --serial emulator-5584` to run it on a disposable Android emulator. See the [package guide](https://github.com/moi-meta/moi/blob/main/docs/plugins.md).

## Public API

Select a call for its parameters, return value, examples and source. For local help use `moi api list moi-pdf`.

### `moi-pdf`

`(import moi-pdf:pdf)`

| Call | Purpose |
| --- | --- |
| [`(pdf/make-font ttf metrics)`](https://moi-meta.github.io/moi/v2.0.0-beta.1/#moi-pdf@0.4.0/make-font) | Combine the trusted, unmodified Vazirmatn 33.003 TTF and matching metrics bytevectors. Use moi-pdf/bundled in an application. |
| [`(pdf/text-width font text points)`](https://moi-meta.github.io/moi/v2.0.0-beta.1/#moi-pdf@0.4.0/text-width) | Measure up to 256 supported characters after contextual shaping. Use integer point sizes from 1 through 200. |
| [`(pdf/write-report output font title headings next-row)`<br>`(pdf/write-report output font title headings next-row cancelled?)`](https://moi-meta.github.io/moi/v2.0.0-beta.1/#moi-pdf@0.4.0/write-report) | Stream A4 PDF to a fresh binary port. Supply one to six heading strings. The callback returns matching string rows, page-break or EOF. Cancel between rows. Limit 512 pages. Discard partial output on error. |

### `moi-pdf/bundled`

`(import moi-pdf/bundled:bundled)`

| Call | Purpose |
| --- | --- |
| [`(bundled/load-font)`](https://moi-meta.github.io/moi/v2.0.0-beta.1/#moi-pdf@0.4.0/bundled/load-font) | Load the embedded OFL font and Persian shaping data from moi assets once. Reuse across exports. |
