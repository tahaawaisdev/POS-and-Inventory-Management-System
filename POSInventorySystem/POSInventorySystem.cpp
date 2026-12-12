// ============================================================
//  POS and Inventory Management System
//  Course : Computer Programming - Bahria University
//  Team   : Muhammad Taha Awais, Aaz Hassan
//
//  The file has 3 parts:
//   PART 1 - Our own logic (struct, vector, functions, files)
//            This is normal C++ like our console programs.
//   PART 2 - Screen update functions (show data in the tables)
//   PART 3 - Windows boilerplate (creates the window and buttons)
//            This part is the standard way Windows makes a GUI.
//
//  Features: add/update/delete products, search, low stock
//  warning, cart + bill with GST, checkout that reduces stock.
// ============================================================

// We use the simple (ANSI) version of Windows so normal "string" works
#undef UNICODE
#undef _UNICODE
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <cctype>

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "/SUBSYSTEM:WINDOWS")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using namespace std;

// ---------- settings ----------
const int TAX_PERCENT = 18;       // GST in percent
const int LOW_STOCK_LIMIT = 5;    // stock at or below this is "LOW"

// ---------- ID numbers of buttons / boxes ----------
#define IDC_ID         101
#define IDC_NAME       102
#define IDC_PRICE      103
#define IDC_QTY        104
#define IDC_SEARCH     105
#define IDC_ADD        106
#define IDC_UPDATE     107
#define IDC_DELETE     108
#define IDC_CLEARFIELDS 109
#define IDC_SHOWALL    110
#define IDC_PLIST      111
#define IDC_SELLQTY    112
#define IDC_ADDCART    113
#define IDC_CART       114
#define IDC_REMOVE     115
#define IDC_CLEARCART  116
#define IDC_CHECKOUT   117

// ============================================================
//  PART 1 : OUR OWN LOGIC
// ============================================================

// one product in the shop
struct Product {
    int id;
    string name;
    double price;
    int qty;       // units in stock
};

// one line in the cart (we store only the ID and how many)
struct CartItem {
    int id;
    int qty;
};

vector<Product> products;   // all products
vector<CartItem> cart;      // current customer's cart

// handles (pointers) to the GUI controls, so we can read/write them
HWND hMain, hId, hName, hPrice, hQty, hSearch, hPList;
HWND hSellQty, hCart, hSub, hTax, hTotal, hLow;

// ---------- small helper functions ----------

// show a message box
void Msg(string text) {
    MessageBox(hMain, text.c_str(), "POS & Inventory System", MB_OK);
}

// read the text written inside a text box
string GetText(HWND box) {
    char buffer[256];
    GetWindowText(box, buffer, 256);
    return string(buffer);
}

// number to text with 2 decimals, e.g. 320 -> "320.00"
string Money(double v) {
    ostringstream out;
    out << fixed << setprecision(2) << v;
    return out.str();
}

// is the text a valid whole number like "25"?
bool IsWholeNumber(string s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++)
        if (!isdigit((unsigned char)s[i])) return false;
    return true;
}

// is the text a valid number like "25" or "25.50"?
bool IsDecimalNumber(string s) {
    if (s.empty()) return false;
    int dots = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '.') dots++;
        else if (!isdigit((unsigned char)s[i])) return false;
    }
    return dots <= 1;
}

// make text lowercase (used for searching)
string ToLower(string s) {
    for (size_t i = 0; i < s.size(); i++)
        s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

// find a product by ID. Returns its position in the vector, or -1
int FindProduct(int id) {
    for (size_t i = 0; i < products.size(); i++)
        if (products[i].id == id) return (int)i;
    return -1;
}

// find an item in the cart by product ID. Returns position or -1
int FindInCart(int id) {
    for (size_t i = 0; i < cart.size(); i++)
        if (cart[i].id == id) return (int)i;
    return -1;
}

// ---------- file handling ----------
// Each line of products.txt looks like:  1|Rice 1kg|320.00|40

void SaveProducts() {
    ofstream file("products.txt");
    for (size_t i = 0; i < products.size(); i++) {
        file << products[i].id << "|" << products[i].name << "|"
            << Money(products[i].price) << "|" << products[i].qty << endl;
    }
}

void AddSampleProduct(int id, string name, double price, int qty) {
    Product p;
    p.id = id;
    p.name = name;
    p.price = price;
    p.qty = qty;
    products.push_back(p);
}

void LoadProducts() {
    products.clear();
    ifstream file("products.txt");
    string line;
    while (getline(file, line)) {
        stringstream parts(line);          // split the line at each '|'
        string a, b, c, d;
        getline(parts, a, '|');
        getline(parts, b, '|');
        getline(parts, c, '|');
        getline(parts, d, '|');
        if (atoi(a.c_str()) > 0)
            AddSampleProduct(atoi(a.c_str()), b, atof(c.c_str()), atoi(d.c_str()));
    }
    if (products.empty()) {                // first run: add some sample items
        AddSampleProduct(1, "Rice 1kg", 320, 40);
        AddSampleProduct(2, "Cooking Oil 1L", 540, 25);
        AddSampleProduct(3, "Sugar 1kg", 150, 3);
        AddSampleProduct(4, "Milk Pack 1L", 280, 0);
        AddSampleProduct(5, "Tea 190g", 290, 12);
        SaveProducts();
    }
}

// ============================================================
//  PART 2 : SHOWING DATA IN THE TABLES
// ============================================================

// add one row to a table (up to 5 columns)
void AddRow(HWND table, string c1, string c2 = "", string c3 = "", string c4 = "", string c5 = "") {
    LVITEM item = {};
    item.mask = LVIF_TEXT;
    item.iItem = ListView_GetItemCount(table);
    item.pszText = (char*)c1.c_str();
    int row = ListView_InsertItem(table, &item);
    ListView_SetItemText(table, row, 1, (char*)c2.c_str());
    ListView_SetItemText(table, row, 2, (char*)c3.c_str());
    ListView_SetItemText(table, row, 3, (char*)c4.c_str());
    ListView_SetItemText(table, row, 4, (char*)c5.c_str());
}

// add a column heading to a table
void AddColumn(HWND table, int number, const char* title, int width) {
    LVCOLUMN col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.pszText = (char*)title;
    col.cx = width;
    ListView_InsertColumn(table, number, &col);
}

// Feature 2 + 3: show products (filtered by the search box) with stock status
void ShowProducts() {
    string filter = ToLower(GetText(hSearch));
    ListView_DeleteAllItems(hPList);

    for (size_t i = 0; i < products.size(); i++) {
        Product p = products[i];
        string idText = to_string(p.id);

        // skip products that do not match the search text
        if (filter != "" &&
            ToLower(p.name).find(filter) == string::npos &&
            idText.find(filter) == string::npos)
            continue;

        string status = "OK";
        if (p.qty == 0) status = "OUT OF STOCK";
        else if (p.qty <= LOW_STOCK_LIMIT) status = "LOW";

        AddRow(hPList, idText, p.name, Money(p.price), to_string(p.qty), status);
    }

    // count low / out of stock items
    int low = 0;
    for (size_t i = 0; i < products.size(); i++)
        if (products[i].qty <= LOW_STOCK_LIMIT) low++;
    string text = "Items low or out of stock: " + to_string(low) +
        "   (total products: " + to_string(products.size()) + ")";
    SetWindowText(hLow, text.c_str());
}

// Feature 4: show the cart and calculate the bill
void ShowCart() {
    ListView_DeleteAllItems(hCart);
    double subtotal = 0;

    for (size_t i = 0; i < cart.size(); i++) {
        int pos = FindProduct(cart[i].id);
        if (pos < 0) continue;
        double lineTotal = products[pos].price * cart[i].qty;
        subtotal = subtotal + lineTotal;
        AddRow(hCart, products[pos].name, Money(products[pos].price),
            to_string(cart[i].qty), Money(lineTotal));
    }

    double tax = subtotal * TAX_PERCENT / 100.0;
    string t1 = "Subtotal:  Rs. " + Money(subtotal);
    string t2 = "GST (" + to_string(TAX_PERCENT) + "%):  Rs. " + Money(tax);
    string t3 = "TOTAL:  Rs. " + Money(subtotal + tax);
    SetWindowText(hSub, t1.c_str());
    SetWindowText(hTax, t2.c_str());
    SetWindowText(hTotal, t3.c_str());
}

void ClearFields() {
    SetWindowText(hId, "");
    SetWindowText(hName, "");
    SetWindowText(hPrice, "");
    SetWindowText(hQty, "");
}

// ID of the product selected in the product table (-1 if none)
int SelectedProductId() {
    int row = ListView_GetNextItem(hPList, -1, LVNI_SELECTED);
    if (row < 0) return -1;
    char buffer[32];
    ListView_GetItemText(hPList, row, 0, buffer, 32);
    return atoi(buffer);
}

// when a row is clicked, copy its values into the text boxes
void FillFieldsFromSelection() {
    int pos = FindProduct(SelectedProductId());
    if (pos < 0) return;
    SetWindowText(hId, to_string(products[pos].id).c_str());
    SetWindowText(hName, products[pos].name.c_str());
    SetWindowText(hPrice, Money(products[pos].price).c_str());
    SetWindowText(hQty, to_string(products[pos].qty).c_str());
}

// ============================================================
//  Feature 1 : add / update / delete products
// ============================================================

// read and check the 4 text boxes. Returns false if something is wrong.
bool ReadProductFields(Product& p) {
    string id = GetText(hId);
    string name = GetText(hName);
    string price = GetText(hPrice);
    string qty = GetText(hQty);

    if (!IsWholeNumber(id) || atoi(id.c_str()) <= 0) {
        Msg("Product ID must be a whole number greater than 0.");
        return false;
    }
    if (name == "") {
        Msg("Please enter the product name.");
        return false;
    }
    if (!IsDecimalNumber(price) || atof(price.c_str()) <= 0) {
        Msg("Price must be a number greater than 0.");
        return false;
    }
    if (!IsWholeNumber(qty)) {
        Msg("Quantity must be a whole number (0 or more).");
        return false;
    }

    for (size_t i = 0; i < name.size(); i++)   // '|' is used in our file, so remove it
        if (name[i] == '|') name[i] = ' ';

    p.id = atoi(id.c_str());
    p.name = name;
    p.price = atof(price.c_str());
    p.qty = atoi(qty.c_str());
    return true;
}

void AddProduct() {
    Product p;
    if (!ReadProductFields(p)) return;
    if (FindProduct(p.id) >= 0) {
        Msg("A product with this ID already exists. Use Update to change it.");
        return;
    }
    products.push_back(p);
    SaveProducts();
    ClearFields();
    ShowProducts();
    Msg("Product added.");
}

void UpdateProduct() {
    Product p;
    if (!ReadProductFields(p)) return;
    int pos = FindProduct(p.id);
    if (pos < 0) {
        Msg("No product with this ID. Use Add to create a new one.");
        return;
    }
    products[pos] = p;

    // if stock became smaller than the cart quantity, fix the cart
    int c = FindInCart(p.id);
    if (c >= 0 && cart[c].qty > p.qty) {
        if (p.qty == 0) cart.erase(cart.begin() + c);
        else cart[c].qty = p.qty;
    }
    SaveProducts();
    ShowProducts();
    ShowCart();
    Msg("Product updated.");
}

void DeleteProduct() {
    int id = SelectedProductId();
    if (id < 0) {
        Msg("Select a product in the list first.");
        return;
    }
    int pos = FindProduct(id);
    string question = "Delete " + products[pos].name + " ?";
    if (MessageBox(hMain, question.c_str(), "Confirm delete", MB_YESNO) != IDYES)
        return;

    int c = FindInCart(id);
    if (c >= 0) cart.erase(cart.begin() + c);   // also remove it from the cart
    products.erase(products.begin() + pos);
    SaveProducts();
    ClearFields();
    ShowProducts();
    ShowCart();
}

// ============================================================
//  Features 4 and 5 : cart and checkout
// ============================================================

void AddToCart() {
    int id = SelectedProductId();
    if (id < 0) {
        Msg("Select a product from the list first.");
        return;
    }
    int pos = FindProduct(id);

    string qtyText = GetText(hSellQty);
    if (!IsWholeNumber(qtyText) || atoi(qtyText.c_str()) <= 0) {
        Msg("Enter a valid quantity (1 or more).");
        return;
    }
    int qty = atoi(qtyText.c_str());

    int c = FindInCart(id);
    int alreadyInCart = 0;
    if (c >= 0) alreadyInCart = cart[c].qty;

    // stock check: cannot sell more than we have
    if (alreadyInCart + qty > products[pos].qty) {
        Msg("Not enough stock. Available: " + to_string(products[pos].qty) +
            ", already in cart: " + to_string(alreadyInCart));
        return;
    }

    if (c >= 0) {
        cart[c].qty = cart[c].qty + qty;
    }
    else {
        CartItem item;
        item.id = id;
        item.qty = qty;
        cart.push_back(item);
    }
    ShowCart();
}

void RemoveFromCart() {
    int row = ListView_GetNextItem(hCart, -1, LVNI_SELECTED);
    if (row < 0) {
        Msg("Select a cart line to remove.");
        return;
    }
    cart.erase(cart.begin() + row);
    ShowCart();
}

void Checkout() {
    if (cart.empty()) {
        Msg("The cart is empty.");
        return;
    }

    // check stock once more before finishing the sale
    for (size_t i = 0; i < cart.size(); i++) {
        int pos = FindProduct(cart[i].id);
        if (pos < 0 || cart[i].qty > products[pos].qty) {
            Msg("Stock has changed. Please check your cart.");
            return;
        }
    }

    // build the receipt text and reduce the stock
    time_t now = time(0);
    ostringstream receipt;
    receipt << "======== RECEIPT ========\n" << ctime(&now) << "\n";

    double subtotal = 0;
    for (size_t i = 0; i < cart.size(); i++) {
        int pos = FindProduct(cart[i].id);
        double lineTotal = products[pos].price * cart[i].qty;
        subtotal = subtotal + lineTotal;
        receipt << products[pos].name << "  x" << cart[i].qty
            << "  =  Rs. " << Money(lineTotal) << "\n";
        products[pos].qty = products[pos].qty - cart[i].qty;   // reduce stock
    }
    double tax = subtotal * TAX_PERCENT / 100.0;
    receipt << "\nSubtotal: Rs. " << Money(subtotal)
        << "\nGST (" << TAX_PERCENT << "%): Rs. " << Money(tax)
        << "\nTOTAL: Rs. " << Money(subtotal + tax)
        << "\n=========================";

    // keep a record of every sale in a file
    ofstream salesFile("sales_log.txt", ios::app);
    salesFile << receipt.str() << "\n\n";

    SaveProducts();
    cart.clear();
    ShowProducts();
    ShowCart();
    MessageBox(hMain, receipt.str().c_str(), "Sale completed", MB_OK);
}

// ============================================================
//  PART 3 : WINDOWS BOILERPLATE (creates the window)
//  These are standard Windows functions. Each helper below just
//  creates one control (label, text box, button) at x, y with
//  a width and height.
// ============================================================

HWND MakeControl(const char* type, const char* text, DWORD style, DWORD extraStyle,
    int x, int y, int w, int h, int id) {
    return CreateWindowEx(extraStyle, type, text, WS_CHILD | WS_VISIBLE | style,
        x, y, w, h, hMain, (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
}

HWND MakeLabel(const char* text, int x, int y, int w, int h = 20) {
    return MakeControl("STATIC", text, 0, 0, x, y, w, h, -1);
}

HWND MakeTextBox(int x, int y, int w, int id) {
    return MakeControl("EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, x, y, w, 24, id);
}

HWND MakeButton(const char* text, int x, int y, int w, int h, int id) {
    return MakeControl("BUTTON", text, BS_PUSHBUTTON, 0, x, y, w, h, id);
}

HWND MakeTable(int x, int y, int w, int h, int id) {
    HWND t = MakeControl(WC_LISTVIEW, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        WS_EX_CLIENTEDGE, x, y, w, h, id);
    ListView_SetExtendedListViewStyle(t, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    return t;
}

// gives every control the normal Windows font
BOOL CALLBACK SetFont(HWND control, LPARAM font) {
    SendMessage(control, WM_SETFONT, (WPARAM)font, TRUE);
    return TRUE;
}

// places all the controls on the window
void BuildWindow() {
    // ----- left side: products -----
    MakeLabel("PRODUCTS", 10, 8, 200);
    MakeLabel("ID", 10, 37, 20);       hId = MakeTextBox(32, 32, 60, IDC_ID);
    MakeLabel("Name", 105, 37, 40);    hName = MakeTextBox(148, 32, 160, IDC_NAME);
    MakeLabel("Price", 320, 37, 40);   hPrice = MakeTextBox(362, 32, 75, IDC_PRICE);
    MakeLabel("Qty", 450, 37, 30);     hQty = MakeTextBox(482, 32, 70, IDC_QTY);

    MakeButton("Add", 10, 68, 100, 28, IDC_ADD);
    MakeButton("Update", 118, 68, 100, 28, IDC_UPDATE);
    MakeButton("Delete", 226, 68, 100, 28, IDC_DELETE);
    MakeButton("Clear Fields", 334, 68, 100, 28, IDC_CLEARFIELDS);

    MakeLabel("Search (name or ID)", 10, 112, 130);
    hSearch = MakeTextBox(145, 106, 300, IDC_SEARCH);
    MakeButton("Show All", 455, 105, 97, 26, IDC_SHOWALL);

    hPList = MakeTable(10, 140, 542, 380, IDC_PLIST);
    AddColumn(hPList, 0, "ID", 50);
    AddColumn(hPList, 1, "Product Name", 190);
    AddColumn(hPList, 2, "Price (Rs.)", 80);
    AddColumn(hPList, 3, "Stock", 60);
    AddColumn(hPList, 4, "Status", 110);

    hLow = MakeLabel("", 10, 530, 540);

    // ----- right side: billing -----
    MakeLabel("BILLING / CART", 575, 8, 200);
    MakeLabel("Qty to sell", 575, 37, 70);
    hSellQty = MakeTextBox(650, 32, 60, IDC_SELLQTY);
    SetWindowText(hSellQty, "1");
    MakeButton("Add Selected Product to Cart", 725, 30, 240, 28, IDC_ADDCART);

    hCart = MakeTable(575, 70, 390, 280, IDC_CART);
    AddColumn(hCart, 0, "Item", 150);
    AddColumn(hCart, 1, "Price", 70);
    AddColumn(hCart, 2, "Qty", 50);
    AddColumn(hCart, 3, "Total", 100);

    MakeButton("Remove Line", 575, 358, 120, 28, IDC_REMOVE);
    MakeButton("Clear Cart", 703, 358, 120, 28, IDC_CLEARCART);

    hSub = MakeLabel("", 575, 400, 390, 22);
    hTax = MakeLabel("", 575, 425, 390, 22);
    hTotal = MakeLabel("", 575, 452, 390, 22);
    MakeButton("CHECKOUT", 575, 490, 390, 42, IDC_CHECKOUT);

    EnumChildWindows(hMain, SetFont, (LPARAM)GetStockObject(DEFAULT_GUI_FONT));
}

// Windows calls this function whenever something happens
// (window created, button clicked, text typed, window closed ...)
LRESULT CALLBACK WindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CREATE) {                 // window is being created
        hMain = hWnd;
        BuildWindow();
        LoadProducts();
        ShowProducts();
        ShowCart();
        return 0;
    }

    if (message == WM_COMMAND) {                // a button was clicked / text changed
        int id = LOWORD(wParam);
        if (id == IDC_ADD)         AddProduct();
        if (id == IDC_UPDATE)      UpdateProduct();
        if (id == IDC_DELETE)      DeleteProduct();
        if (id == IDC_CLEARFIELDS) ClearFields();
        if (id == IDC_SHOWALL)     SetWindowText(hSearch, "");
        if (id == IDC_ADDCART)     AddToCart();
        if (id == IDC_REMOVE)      RemoveFromCart();
        if (id == IDC_CLEARCART) { cart.clear(); ShowCart(); }
        if (id == IDC_CHECKOUT)    Checkout();
        if (id == IDC_SEARCH && HIWORD(wParam) == EN_CHANGE)
            ShowProducts();                     // live search while typing
        return 0;
    }

    if (message == WM_NOTIFY) {                 // a table row was selected
        NMHDR* info = (NMHDR*)lParam;
        if (info->idFrom == IDC_PLIST && info->code == LVN_ITEMCHANGED) {
            NMLISTVIEW* n = (NMLISTVIEW*)lParam;
            if ((n->uChanged & LVIF_STATE) && (n->uNewState & LVIS_SELECTED))
                FillFieldsFromSelection();
        }
        return 0;
    }

    if (message == WM_DESTROY) {                // window closed
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

// main() of a Windows program: registers and shows the window,
// then keeps running until the window is closed
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "POSMainWindow";
    RegisterClass(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT size = { 0, 0, 985, 560 };
    AdjustWindowRect(&size, style, FALSE);
    HWND window = CreateWindow("POSMainWindow", "POS and Inventory Management System",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        size.right - size.left, size.bottom - size.top,
        NULL, NULL, hInst, NULL);
    ShowWindow(window, nShow);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}