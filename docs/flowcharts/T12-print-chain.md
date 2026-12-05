# T12 - printChain (`sortStores`, `collectStores`, `printChain`)

Input: `stockList` (`const std::vector<StockItem>&`, all stores loaded from `inventory.csv`).  
Output: Prints the `CHAIN SUMMARY` table (counts of `Out`, `Crit`, `Low`, `Avail` for every store, sorted ascending by `storeId`).


![Flowchart sortStores](T12-sort-stores.drawio.png)
![Flowchart collectStores](T12-collect-stores.drawio.png)
![Flowchart printChain](T12-print-chain.drawio.png)

## Pseudocode

    FUNCTION sortStores(stores)
        n = stores.size()
        FOR start = 0 TO n - 2
            smallest = start
            FOR i = start + 1 TO n - 1
                IF stores[i] < stores[smallest] THEN
                    smallest = i
                END IF
            END FOR
            SWAP stores[start] AND stores[smallest]
        END FOR
        RETURN
    END FUNCTION

    FUNCTION collectStores(stockList)
        stores = empty list
        m = stockList.size()
        FOR i = 0 TO m - 1
            found = false
            s = stores.size()
            FOR j = 0 TO s - 1
                IF stores[j] == stockList[i].storeId THEN
                    found = true
                    BREAK
                END IF
            END FOR
            IF NOT found THEN
                stores.push_back(stockList[i].storeId)
            END IF
        END FOR

        CALL sortStores(stores)
        RETURN stores
    END FUNCTION

    FUNCTION printChain(stockList)
        stores = CALL collectStores(stockList)
        PRINT "CHAIN SUMMARY" and table header (Store, Out, Crit, Low, Avail)

        n = stores.size()
        FOR i = 0 TO n - 1
            outCount = 0
            critCount = 0
            lowCount = 0
            availCount = 0
            CALL countByLevel(stockList, stores[i], outCount, critCount, lowCount, availCount)
            PRINT stores[i], outCount, critCount, lowCount, availCount
        END FOR

        IF n == 0 THEN
            PRINT "none"
        END IF
        RETURN
    END FUNCTION

## Tests

| Command | Expected |
| --- | --- |
| `bin/p1 data/sample S001 P003` | `S001 1 2 3 2` (brief section 6) |
| `bin/p1 data/full S001` | S001 `3 5 6 26`, S002 `2 9 3 26`, S003 `1 5 4 30`, sorted by store id; each row equals that store's Summary |
| `bin/p1 data/edge/empty` | `none`, no crash |
| `bin/p1 data/edge/dirty` | `S001 0 0 1 0` |
