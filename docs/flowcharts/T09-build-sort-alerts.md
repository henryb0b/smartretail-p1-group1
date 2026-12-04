# T09 - Build, sort, and print alerts

- `comesBefore(a, b)`: Input two alerts `a`, `b`; Output `true` if `a` comes before `b` by priority `level` ascending -> `stock` ascending -> `productId` ascending.
- `buildAlerts(products, stockList, storeId)`: Input `products`, `stockList`, `storeId`; Output list of alerts for all non-AVAILABLE (`level != 0`) products in `storeId`.
- `sortAlerts(alerts)`: Input/Output list `alerts` sorted in place using bubble sort with early exit (`swapped`).
- `printAlerts(alerts)`: Input `alerts`; Output prints the aligned `ALERTS` section to standard output.

## Flowcharts

![Flowchart T09 comesBefore](T09-comes-before.drawio.png)
![Flowchart T09 buildAlerts](T09-build-alerts.drawio.png)
![Flowchart T09 sortAlerts](T09-sort-alerts.drawio.png)
![Flowchart T09 printAlerts](T09-print-alerts.drawio.png)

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
        SET alerts = {}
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

    // 4. printAlerts(alerts)
    START printAlerts(alerts)
        SET n = alerts.size()
        PRINT newline + "ALERTS (highest priority first) - " + n + " alerts" + newline

        FOR i = 0 TO n - 1 DO
            SET status = statusName(alerts[i].level)
            SET tag = "[" + status + "]"

            PRINT right-aligned width 2 (i + 1) + ". "
            PRINT left-aligned width 15 tag
            PRINT left-aligned width 6 alerts[i].productId

            IF alerts[i].stock > 0 THEN
                PRINT left-aligned width 27 alerts[i].name + " stock " + alerts[i].stock + newline
            ELSE
                PRINT left-aligned alerts[i].name + newline
            END IF
        END FOR

        SET output alignment TO right
    END
