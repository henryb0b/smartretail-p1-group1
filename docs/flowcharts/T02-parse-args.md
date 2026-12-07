# T02 – parseArgs(args, opt)

Input: `args` (vector<string>, the command-line arguments without the program name), `opt` (Options, passed by reference).
Output: `true` if the arguments are valid (results written into `opt`), `false` if the syntax is wrong.

Syntax: `p1 <data_folder> [store_id] [product_id] [--export <file.csv>] [--compare <old_file.csv>]`

![Flowchart T02](T02-parse-args.drawio.png)

Pseudocode:

    IF args.size() < 1 THEN
        PRINT "Error: missing data folder" TO cerr
        RETURN false
    opt.dataDir = args[0]
    positional = 0
    FOR i = 1 TO args.size() - 1
        IF args[i] = "--export" OR args[i] = "--compare" THEN
            IF i + 1 >= args.size() THEN
                PRINT "Error: " + args[i] + " needs a file name" TO cerr
                RETURN false
            IF args[i] = "--export" THEN opt.exportPath = args[i + 1]
            ELSE opt.comparePath = args[i + 1]
            i = i + 1                      // skip the file name just read
        ELSE IF args[i] starts with "--" THEN
            PRINT "Error: unknown option " + args[i] TO cerr
            RETURN false
        ELSE IF positional = 0 THEN
            opt.storeId = args[i]
            positional = positional + 1
        ELSE IF positional = 1 THEN
            opt.productId = args[i]
            positional = positional + 1
        ELSE
            PRINT "Error: too many arguments: " + args[i] TO cerr
            RETURN false
    RETURN true

Defaults (in struct Options): `storeId = "S001"`; an empty `productId`, `exportPath` or `comparePath` means the option is not used.

Tests (run from the repository root after `g++ -std=c++17 -Wall -Wextra src/main.cpp -o bin/p1`; `main` prints the Usage line after every error):

| Command | Expected | Actual | Pass/Fail |
| --- | --- | --- | --- |
| `./bin/p1` | `Error: missing data folder` + Usage, exit code 1 | `Error: missing data folder`, Usage, exit code 1 | Pass |
| `./bin/p1 data/sample` | Report for the default store S001, no SEARCH line, exit code 0 | `SMART SHELF REPORT - S001`, no SEARCH line, exit code 0 | Pass |
| `./bin/p1 data/sample S001 P003` | Report for S001 and `SEARCH P003: ...`, exit code 0 | Report for S001, `SEARCH P003: P003 Nike Vomero 18 \| stock 0 \| OUT OF STOCK`, exit code 0 | Pass |
| `./bin/p1 data/full S002 --export bin/alerts.csv` | Report for S002, then `Exported N alerts to bin/alerts.csv`, exit code 0 | `SMART SHELF REPORT - S002`, `Exported 14 alerts to bin/alerts.csv`, exit code 0 | Pass |
| `./bin/p1 data/full --export` | `Error: --export needs a file name` + Usage, exit code 1 | `Error: --export needs a file name`, Usage, exit code 1 | Pass |
| `./bin/p1 data/full --abc` | `Error: unknown option --abc` + Usage, exit code 1 | `Error: unknown option --abc`, Usage, exit code 1 | Pass |
| `./bin/p1 data/full S001 P003 x` | `Error: too many arguments: x` + Usage, exit code 1 | `Error: too many arguments: x`, Usage, exit code 1 | Pass |

The export test writes into `bin/` (ignored by Git), so the file is never committed.