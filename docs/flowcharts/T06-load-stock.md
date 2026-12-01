# T06 - loadStock(path, products, stockList)

Input: `path` (string - path to `inventory.csv`), `products` (vector of `Product` records loaded from `products.csv`, sorted by `id` ascending for `findProduct` binary search), `stockList` (vector of `StockItem` records to populate).  
Output: `true` if the file is opened and read without fatal open error; `false` if the file cannot be opened.

![Flowchart T06](T06-load-stock.drawio.png)

Pseudocode:

    FUNCTION loadStock(path, products, stockList)
        OPEN file AT path
        IF file IS NOT OPEN THEN
            PRINT "Error: cannot open file " + path TO cerr
            RETURN false
        END IF

        CLEAR stockList
        SET lineNum = 1

        IF NOT READ header line FROM file INTO line THEN
            CLOSE file
            RETURN true
        END IF

        WHILE READ next line FROM file INTO line DO
            INCREMENT lineNum
            SET cleanLine = trimField(line)
            IF cleanLine IS EMPTY THEN
                CONTINUE
            END IF

            SET cols = splitLine(cleanLine)
            IF cols.size() != 3 THEN
                PRINT "Warning (line " + lineNum + "): expected 3 columns, got " + cols.size() + ". Row skipped." TO cerr
                CONTINUE
            END IF

            SET storeId = trimField(cols[0])
            SET productId = trimField(cols[1])
            SET stockStr = trimField(cols[2])

            IF storeId IS EMPTY OR productId IS EMPTY THEN
                PRINT "Warning (line " + lineNum + "): empty store_id or product_id. Row skipped." TO cerr
                CONTINUE
            END IF

            IF NOT parseStock(stockStr, stockVal) THEN
                PRINT "Warning (line " + lineNum + "): invalid stock '" + stockStr + "'. Row skipped." TO cerr
                CONTINUE
            END IF

            IF findProduct(products, productId) == -1 THEN
                PRINT "Warning (line " + lineNum + "): product_id '" + productId + "' not found in products.csv. Row skipped." TO cerr
                CONTINUE
            END IF

            IF findStockItem(stockList, storeId, productId) != -1 THEN
                PRINT "Warning (line " + lineNum + "): duplicate key (" + storeId + ", " + productId + "). Row skipped." TO cerr
                CONTINUE
            END IF

            SET item = StockItem{storeId, productId, stockVal}
            APPEND item TO stockList
        END WHILE

        CLOSE file
        RETURN true
    END FUNCTION
