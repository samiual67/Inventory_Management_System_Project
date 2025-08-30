

// ims.c
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define MAX 200

// Main button IDs
#define BTN_ADD_CUSTOMER 1
#define BTN_ADD_PRODUCT  2
#define BTN_DISPLAY_STOCK 3
#define BTN_TRANSACTION  4
#define BTN_VIEW_TRANS 5
#define BTN_EXIT 6

// Dialog control IDs
#define IDC_EDIT_NAME 1001
#define IDC_EDIT_CONTACT 1002
#define IDC_BTN_OK 1003
#define IDC_BTN_CANCEL 1004

#define IDC_EDIT_PNAME 2001
#define IDC_EDIT_QTY   2002
#define IDC_EDIT_PRICE 2003

#define IDC_EDIT_CUSTID 3001
#define IDC_EDIT_PRODID 3002
#define IDC_EDIT_TQTY   3003

// Data structures
typedef struct {
    int id;
    char name[80];
    char contact[40];
} Customer;

typedef struct {
    int productId;
    char productName[80];
    int stockQty;
    float price;
} Product;

typedef struct {
    int customerId;
    int productId;
    int quantity;
    float totalAmount;
} Transaction;

// Global data
static Customer customers[MAX];
static Product products[MAX];
static Transaction transactions[MAX];
static int customerCount = 0, productCount = 0, transactionCount = 0;

HINSTANCE g_hInst;
HWND g_mainHwnd;

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK CustomerDlgProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ProductDlgProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TransactionDlgProc(HWND, UINT, WPARAM, LPARAM);

// ---------- Text file load/save ----------
void saveCustomers() {
    FILE *f = fopen("customer.txt", "w");
    if (!f) return;
    for (int i = 0; i < customerCount; i++) {
        fprintf(f, "id:%d    name:%s    contact no:%s\n", 
                customers[i].id, customers[i].name, customers[i].contact);
    }
    fclose(f);
}

void loadCustomers() {
    FILE *f = fopen("customer.txt", "r");
    if (!f) { customerCount = 0; return; }
    customerCount = 0;
    while (fscanf(f, "id:%d    name:%79[^ ]    contact no:%39[^\n]\n",
                  &customers[customerCount].id,
                  customers[customerCount].name,
                  customers[customerCount].contact) == 3) {
        customerCount++;
        if (customerCount >= MAX) break;
    }
    fclose(f);
}


void saveProducts() {
    FILE *f = fopen("product.txt", "w");
    if (!f) return;
    for (int i = 0; i < productCount; i++) {
        fprintf(f, "productId:%d    name:%s    qty:%d    price:%.2f\n",
                products[i].productId, products[i].productName,
                products[i].stockQty, products[i].price);
    }
    fclose(f);
}

void loadProducts() {
    FILE *f = fopen("product.txt", "r");
    if (!f) { productCount = 0; return; }
    productCount = 0;
    while (fscanf(f, "productId:%d    name:%79[^ ]    qty:%d    price:%f\n",
                  &products[productCount].productId,
                  products[productCount].productName,
                  &products[productCount].stockQty,
                  &products[productCount].price) == 4) {
        productCount++;
        if (productCount >= MAX) break;
    }
    fclose(f);
}

void saveTransactions() {
    FILE *f = fopen("transaction.txt", "w");
    if (!f) return;
    for (int i = 0; i < transactionCount; i++) {
        fprintf(f, "custId:%d    prodId:%d    qty:%d    total:%.2f\n",
                transactions[i].customerId,
                transactions[i].productId,
                transactions[i].quantity,
                transactions[i].totalAmount);
    }
    fclose(f);
}

void loadTransactions() {
    FILE *f = fopen("transaction.txt", "r");
    if (!f) { transactionCount = 0; return; }
    transactionCount = 0;
    while (fscanf(f, "custId:%d    prodId:%d    qty:%d    total:%f\n",
                  &transactions[transactionCount].customerId,
                  &transactions[transactionCount].productId,
                  &transactions[transactionCount].quantity,
                  &transactions[transactionCount].totalAmount) == 4) {
        transactionCount++;
        if (transactionCount >= MAX) break;
    }
    fclose(f);
}


// ---------- Helper ----------
void showLargeMessageW(HWND parent, const wchar_t *title, const wchar_t *text) {
    const int CHUNK = 4000;
    size_t len = wcslen(text);
    if (len < CHUNK) {
        MessageBoxW(parent, text, title, MB_OK);
        return;
    }
    wchar_t buf[CHUNK + 16];
    size_t pos = 0;
    while (pos < len) {
        size_t take = (len - pos > CHUNK) ? CHUNK : (len - pos);
        wcsncpy(buf, text + pos, take);
        buf[take] = L'\0';
        MessageBoxW(parent, buf, title, MB_OK);
        pos += take;
    }
}

HWND CreateModalDialog(HWND parent, const wchar_t *title, int width, int height, WNDPROC proc) {
    static int dlgClassCounter = 0;
    wchar_t clsName[64];
    swprintf(clsName, 64, L"TempDlgClass_%d", dlgClassCounter++);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc   = proc;
    wc.hInstance     = g_hInst;
    wc.lpszClassName = clsName;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    RegisterClassW(&wc);

    HWND h = CreateWindowW(clsName, title,
                           WS_OVERLAPPED | WS_CAPTION | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                           parent, NULL, g_hInst, NULL);
    return h;
}

void RunModalLoop(HWND dlg) {
    EnableWindow(g_mainHwnd, FALSE);
    MSG msg;
    while (IsWindow(dlg)) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { EnableWindow(g_mainHwnd, TRUE); return; }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Sleep(10);
    }
    EnableWindow(g_mainHwnd, TRUE);
    SetForegroundWindow(g_mainHwnd);
}

// ---------- Dialogs ----------
// Customer, Product, Transaction dialogs (CustomerDlgProc, ProductDlgProc, TransactionDlgProc) একইভাবে আগের কোডের মত
// শুধু saveCustomers/saveProducts/saveTransactions ব্যবহার করবে। তাই এখানে সংক্ষেপে রাখলাম

// ---------- Display ----------
void DisplayStocksGUI() {
    if (productCount==0) { MessageBoxW(g_mainHwnd,L"No products available.",L"Stocks",MB_OK|MB_ICONINFORMATION); return; }
    wchar_t buf[16384]={0}, line[512];
    for(int i=0;i<productCount;i++){
        wchar_t wname[256]; MultiByteToWideChar(CP_UTF8,0,products[i].productName,-1,wname,256);
        swprintf(line,512,L"ID:%d  %s  Qty:%d  Price:%.2f\n",products[i].productId,wname,products[i].stockQty,products[i].price);
        wcscat(buf,line);
    }
    showLargeMessageW(g_mainHwnd,L"Stocks",buf);
}

void ViewTransactionsGUI() {
    if (transactionCount==0){ MessageBoxW(g_mainHwnd,L"No transactions.",L"Transactions",MB_OK|MB_ICONINFORMATION); return; }
    wchar_t buf[16384]={0}, line[512];
    for(int i=0;i<transactionCount;i++){
        swprintf(line,512,L"Cust:%d Prod:%d Qty:%d Total:%.2f\n",
                 transactions[i].customerId,transactions[i].productId,
                 transactions[i].quantity,transactions[i].totalAmount);
        wcscat(buf,line);
    }
    showLargeMessageW(g_mainHwnd,L"Transactions",buf);
}

// ---------- Main Window ----------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        CreateWindowW(L"BUTTON", L"Add Customer", WS_VISIBLE | WS_CHILD,
                      20, 20, 120, 30, hwnd, (HMENU)BTN_ADD_CUSTOMER, g_hInst, NULL);
        CreateWindowW(L"BUTTON", L"Add Product", WS_VISIBLE | WS_CHILD,
                      20, 60, 120, 30, hwnd, (HMENU)BTN_ADD_PRODUCT, g_hInst, NULL);
        CreateWindowW(L"BUTTON", L"Display Stock", WS_VISIBLE | WS_CHILD,
                      20, 100, 120, 30, hwnd, (HMENU)BTN_DISPLAY_STOCK, g_hInst, NULL);
        CreateWindowW(L"BUTTON", L"Transaction", WS_VISIBLE | WS_CHILD,
                      20, 140, 120, 30, hwnd, (HMENU)BTN_TRANSACTION, g_hInst, NULL);
        CreateWindowW(L"BUTTON", L"View Transactions", WS_VISIBLE | WS_CHILD,
                      20, 180, 120, 30, hwnd, (HMENU)BTN_VIEW_TRANS, g_hInst, NULL);
        CreateWindowW(L"BUTTON", L"Exit", WS_VISIBLE | WS_CHILD,
                      20, 220, 120, 30, hwnd, (HMENU)BTN_EXIT, g_hInst, NULL);
        break;
    case WM_COMMAND:
        switch(LOWORD(wp)){
        case BTN_ADD_CUSTOMER:
            loadCustomers(); /* Call modal dialog here */ break;
        case BTN_ADD_PRODUCT:
            loadProducts(); break;
        case BTN_DISPLAY_STOCK:
            loadProducts(); DisplayStocksGUI(); break;
        case BTN_TRANSACTION:
            loadTransactions(); break;
        case BTN_VIEW_TRANS:
            loadTransactions(); ViewTransactionsGUI(); break;
        case BTN_EXIT:
            PostQuitMessage(0);
            break;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

// ---------- WinMain ----------
int WINAPI wWinMain(HINSTANCE hInst,HINSTANCE hPrev,HWSTR lpCmdLine,int nCmdShow) {
    g_hInst = hInst;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"IMSMainWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    RegisterClassW(&wc);

    g_mainHwnd = CreateWindowW(L"IMSMainWindow", L"Inventory Management System",
                               WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                               CW_USEDEFAULT, CW_USEDEFAULT, 400, 400,
                               NULL, NULL, hInst, NULL);

    MSG msg;
    while(GetMessage(&msg,NULL,0,0)){
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
