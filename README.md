# 8-bit checksum distribution analysis

c17 tool comparing nine 8-bit checksum operations on [seclists](https://github.com/danielmiessler/SecLists) username and password wordlists, exporting stats to csv and 3x3 histograms via gnuplot.

## datasets

- usernames: `Usernames/xato-net-10-million-usernames-dup.txt` (624,370 entries)
- passwords: `Passwords/Common-Credentials/xato-net-10-million-passwords-dup.txt` (755,994 entries)

## build and run

requires `gcc`, `make`, `gnuplot` (`pngcairo`), and `curl` (for `make download`).

```bash
make download   # download datasets into data/
make test       # build and run unit tests
make            # build checksum_analysis
make run        # generate results/summary.csv, usernames.png, passwords.png
```

custom inputs and output directory:

```bash
./checksum_analysis <usernames_wordlist> <passwords_wordlist> <output_dir>
```

## results

summary table: `results/summary.csv`

![usernames](results/usernames.png)

![passwords](results/passwords.png)
