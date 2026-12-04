# T09 - Build and sort alerts

- `comesBefore(a, b)`: Input `a`, `b` (`const Alert&`); Output `bool` (`true` if `a` comes before `b` by `level` asc -> `stock` asc -> `productId` asc).
- `buildAlerts(products, stockList, storeId)`: Input `products` (`const vector<Product>&`), `stockList` (`const vector<StockItem>&`), `storeId` (`const string&`); Output `vector<Alert>` containing all non-AVAILABLE (`level != 0`) products of `storeId`.
- `sortAlerts(alerts)`: Input/Output `alerts` (`vector<Alert>&`) sorted in place using bubble sort with early exit (`swapped`).

## Flowcharts

![Flowchart T09 comesBefore](T09-comes-before.png)
![Flowchart T09 buildAlerts](T09-build-alerts.png)
![Flowchart T09 sortAlerts](T09-sort-alerts.png)

## Pseudocode

    // 1. comesBefore(a, b)
    START comesBefore(a, b)
        SET result = false
        IF a.level != b.level THEN
            SET result = (a.level < b.level)
        ELSE IF a.stock != b.stock THEN
            SET result = (a.stock < b.stock)
        ELSE
            SET result = (a.productId < b.productId)
        END IF
        RETURN result
    END

    // 2. buildAlerts(products, stockList, storeId)
    START buildAlerts(products, stockList, storeId)
        SET alerts = empty vector<Alert>
        SET n = stockList.size()
        SET i = 0
        WHILE i < n
            IF stockList[i].storeId == storeId THEN
                CALL level = stockLevel(stockList[i].stock)
                IF level != 0 THEN
                    CALL prodIdx = findProduct(products, stockList[i].productId)
                    IF prodIdx != -1 THEN
                        SET alert.storeId = stockList[i].storeId
                        SET alert.productId = stockList[i].productId
                        SET alert.name = products[prodIdx].name
                        SET alert.stock = stockList[i].stock
                        SET alert.level = level
                        APPEND alert to alerts
                    END IF
                END IF
            END IF
            SET i = i + 1
        END WHILE
        RETURN alerts
    END

    // 3. sortAlerts(alerts)
    START sortAlerts(alerts)
        SET n = alerts.size()
        SET pass = 0
        WHILE pass < n - 1
            SET swapped = false
            SET i = 0
            WHILE i < n - 1 - pass
                CALL shouldSwap = comesBefore(alerts[i + 1], alerts[i])
                IF shouldSwap THEN
                    SWAP alerts[i] and alerts[i + 1]
                    SET swapped = true
                END IF
                SET i = i + 1
            END WHILE
            IF !swapped THEN
                BREAK
            END IF
            SET pass = pass + 1
        END WHILE
    END

