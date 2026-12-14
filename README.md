# POS and Inventory Management System

A Windows desktop application written in **C++** for a small grocery or convenience shop. It combines **billing (Point of Sale)** and **stock keeping (Inventory Management)** in one program: the same product record gives the price for the bill and loses the quantity after the sale.

---

## Features

1. **Manage products:** add, update and delete products (ID, name, price, stock) with input checks.
2. **Search:** the product table filters live while you type, by name or ID (not case sensitive).
3. **Stock status:** every product shows `OK`, `LOW` (5 or fewer) or `OUT OF STOCK`, plus a count of items that need attention.
4. **Cart and bill:** add products to a cart; the program calculates line totals, subtotal, 18% GST and the final total in Rs.
5. **Checkout:** reduces stock, shows a receipt, saves the data and logs the sale. A sale is blocked if the cart is empty or the quantity is more than the available stock.

Data is saved in text files, so nothing is lost when the program is closed.

## Built with

- C++ (standard library: `string`, `vector`, `fstream`, `sstream`, `iomanip`, `ctime`)
- Microsoft Visual Studio, project type **Windows Desktop Application**
- Windows API (Win32) for the window, buttons, text boxes and tables

## How to run

1. Clone or download this repository.
2. Open the project (the `.sln` file) in **Visual Studio**.
3. Make sure `POSInventorySystem.cpp` is the only source file that contains `WinMain`.
4. Set the configuration to **Debug** and **x64**.
5. Press **Ctrl+F5** to build and run.

On the first run the program creates `products.txt` with 5 sample products. To reset all data, close the program and delete `products.txt`.

## How to use

- **Add a product:** fill ID, Name, Price and Qty, then click **Add**.
- **Update / Delete:** click a product row (its values appear in the boxes), edit them and click **Update**, or click **Delete**.
- **Search:** type in the Search box. Click **Show All** to clear it.
- **Sell:** click a product row, enter the quantity to sell, click **Add Selected Product to Cart**, then click **CHECKOUT**.

## Code structure

All code is in `POSInventorySystem.cpp`, divided into three parts:

| Part | Content |
|---|---|
| Part 1 | Our own logic: `struct Product`, `struct CartItem`, vectors, validation, file save / load, add / update / delete, add to cart, checkout |
| Part 2 | Functions that show data in the tables (`ShowProducts`, `ShowCart`) |
| Part 3 | Windows code that creates the window and passes clicks to our functions (`WinMain`, `WindowProc`) |

Architecture: **GUI layer** (window and controls) → **logic layer** (our C++ functions) → **data layer** (vectors in memory and text files).

## Data files

| File | Purpose |
|---|---|
| `products.txt` | All products, one per line: `id|name|price|qty` |
| `sales_log.txt` | A receipt is appended here after every completed sale |

Both files are created in the folder where the program runs.

## Settings

Two constants at the top of `POSInventorySystem.cpp` can be changed:

```cpp
const int TAX_PERCENT = 18;      // GST in percent
const int LOW_STOCK_LIMIT = 5;   // stock at or below this is "LOW"
```

## Testing

The program was tested with test cases covering normal use and wrong input, for example duplicate IDs, an invalid price, an empty name, search, low-stock status, bill calculation (2 × Rs. 320 gives subtotal 640.00, GST 115.20, total 755.20), selling more than the stock, an empty cart, and data being kept after restart.

## Limitations

- One user at a time, no login
- No receipt printing or barcode support
- No sales report screen
- One tax rate for all products
- Data is stored in plain text files

## Future work

- Owner / cashier login
- Daily and monthly sales reports
- Barcode scanning and receipt printing
- Product categories and discounts
- A database (for example SQLite) instead of text files

## Authors

- **Muhammad Taha Awais**: data structures, file handling, product management, search and stock logic
- **Aaz Hassan**: window design, cart, billing and checkout

Made for educational purposes as a university course project.

Name: Aaz Hassan
Roll No: 01-135262-061

