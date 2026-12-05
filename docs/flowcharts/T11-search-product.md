# T11 – searchProduct(products, stockList, storeId, productId)

Input: `products` (catalogue, sorted by id), `stockList` (stock rows of every store), `storeId` (the store of the report), `productId` (from the command line; `""` when none was given).
Output: one line on standard output, or nothing when `productId` is empty.

Brief (section 5): "Search for 1 product_id given on the command line. If it is not in the catalogue or not in the store, say so clearly." Section 6 example: `SEARCH P003: P003 Nike Vomero 18 | stock 0 | OUT OF STOCK`.

The function reuses `findProduct` (T05, recursive binary search) to find the product and `findStockItem` (T06) to find its row in the store; `stockLevel` and `statusName` (T03) give the status.

![Flowchart searchProduct](T11-search-product.drawio.png)

## Pseudocode

    START searchProduct(products, stockList, storeId, productId)
        IF productId = "" THEN
            RETURN                                   // no search asked for
        END IF
        PRINT "SEARCH " + productId + ": "
        SET productIndex = findProduct(products, productId)
        IF productIndex = -1 THEN
            PRINT productId + " not found in the catalogue"
            RETURN
        END IF
        SET name = products[productIndex].name
        SET stockIndex = findStockItem(stockList, storeId, productId)
        IF stockIndex = -1 THEN
            PRINT productId + " " + name + " | not stocked in store " + storeId
            RETURN
        END IF
        SET stock = stockList[stockIndex].stock
        SET status = statusName(stockLevel(stock))
        PRINT productId + " " + name + " | stock " + stock + " | " + status
    END

## Tests

| Command | Expected | Result |
|---|---|---|
| `bin/p1 data/sample S001 P003` | `SEARCH P003: P003 Nike Vomero 18 \| stock 0 \| OUT OF STOCK` (brief section 6, TC01) | ✅ |
| `bin/p1 data/full S001 P999` | `SEARCH P999: P999 not found in the catalogue` (brief TC07) | ✅ |
| `bin/p1 data/full S003 P041` | `P041 not found in the catalogue` (its line in products.csv has a negative price and is skipped, TC04) | ✅ |
| `bin/p1 data/sample S002 P003` | `SEARCH P003: P003 Nike Vomero 18 \| not stocked in store S002` | ✅ |
| `bin/p1 data/full S001 P026` | `... \| stock 6 \| AVAILABLE` (boundary 6) | ✅ |
| `bin/p1 data/full S002 P018` | `... \| stock 1 \| CRITICAL` | ✅ |
| `bin/p1 data/sample S001` | no `SEARCH` line (no product_id given) | ✅ |
| `bin/p1 data/edge/empty S001 P001` | `P001 not found in the catalogue`, no crash | ✅ |