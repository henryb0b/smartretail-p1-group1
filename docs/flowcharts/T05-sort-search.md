# T05 – sortProducts(products)

Input: `products` (vector<Product>, passed by reference, any order).
Output: none; `products` is sorted ascending by `id` (selection sort).

![Flowchart sortProducts](T05-sort-products.drawio.png)

Pseudocode:

    n = static_cast<int>(products.size())
    FOR start = 0 WHILE start < n - 1, ++start
        smallest = start
        FOR i = start + 1 WHILE i < n, ++i
            IF products[i].id < products[smallest].id THEN smallest = i
        swap products[start] and products[smallest]

## binarySearch(products, id, low, high)

Input: `products` (vector<Product>, sorted ascending by `id`), `id` (string, the product id to find), `low`, `high` (int, the search range).
Output: the index of `id` in `products`, or `-1` if it is not found.

![Flowchart binarySearch](T05-binary-search.drawio.png)

Pseudocode:

    IF low > high THEN RETURN -1                  // base case: not found
    mid = low + (high - low) / 2
    IF products[mid].id == id THEN RETURN mid     // base case: found
    IF products[mid].id < id THEN
        result = binarySearch(products, id, mid + 1, high)   // right half
    ELSE
        result = binarySearch(products, id, low, mid - 1)    // left half
    RETURN result

## findProduct(products, id)

Input: `products` (vector<Product>, sorted ascending by `id`), `id` (string, the product id to find).
Output: the index of `id` in `products`, or `-1` if it is not found.

![Flowchart findProduct](T05-find-product.drawio.png)

Pseudocode:

    high = static_cast<int>(products.size()) - 1
    result = binarySearch(products, id, 0, high)
    RETURN result

Tests (catalogue: `data/full/products.csv` with the rows reversed, 40 valid products after `loadProducts`):

| Call | Result |
| --- | --- |
| `sortProducts` on the reversed list | `P001 ... P040` in ascending order |
| `findProduct("P001")` | `0` (first element) |
| `findProduct("P020")` | `19` (middle element) |
| `findProduct("P040")` | `39` (last element) |
| `findProduct("P000")` | `-1` (smaller than every id) |
| `findProduct("P999")` | `-1` (larger than every id) |
| `findProduct("P041")` | `-1` (row skipped by `loadProducts`) |
| `findProduct("P001")` on `data/edge/empty` | `-1` (empty catalogue: `high = -1`, so `low > high` at once) |
| `findProduct("P001")` on `data/edge/dirty` | `0` (one product: `low = high = 0`) |