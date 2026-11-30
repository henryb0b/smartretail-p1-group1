# T06 - loadStock(path, products, stockList)

Input: `path` (string - path to `inventory.csv`), `products` (vector of `Product` records loaded from `products.csv`), `stockList` (vector of `StockItem` records to populate).  
Output: `true` if the file is opened and read without fatal open error; `false` if the file cannot be opened.

![Flowchart T06](T06-load-stock.drawio.png)

Pseudocode:
```text
FUNCTION loadStock(path, products, stockList)
    OPEN file AT path
    IF file IS NOT OPEN THEN
        PRINT "Error: Cannot open file " + path TO cerr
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
        IF trimField(line) IS EMPTY THEN
            CONTINUE
        END IF

        SET cols = splitCsvLine(line)
        IF cols.size() != 3 THEN
            PRINT "Warning: inventory.csv line " + lineNum + ": invalid column count" TO cerr
            CONTINUE
        END IF

        SET storeId = trimField(cols[0])
        SET productId = trimField(cols[1])
        SET stockStr = trimField(cols[2])

        IF storeId IS EMPTY OR productId IS EMPTY OR NOT parseNonNegativeInt(stockStr, stock) THEN
            PRINT "Warning: inventory.csv line " + lineNum + ": invalid or negative stock" TO cerr
            CONTINUE
        END IF

        IF findProduct(products, productId) == -1 THEN
            PRINT "Warning: inventory.csv line " + lineNum + ": product_id not found in catalogue" TO cerr
            CONTINUE
        END IF

        IF findStockItem(stockList, storeId, productId) != -1 THEN
            CONTINUE
        END IF

        SET item = StockItem{storeId, productId, stock}
        APPEND item TO stockList
    END WHILE

    CLOSE file
    RETURN true
END FUNCTION