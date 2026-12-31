/* The window of sh4check.exe. Csh4checkDlg::check asks CheckSpec.dll about each part of the computer and builds a tree from the answers: a line for the
   part, under it what the game requires and what is recommended. Before each requirement a small picture says whether it is reached. What was found is also
   written into two files beside the program: sh4.log as text, and sh4_caps.dat, the bytes of Direct3D's D3DCAPS8.

   The frame of the class is what the project wizard of Visual Studio .NET writes. */
#include "stdafx.h"
#include "sh4check.h"
#include "sh4checkDlg.h"
#include "../CheckSpec/CheckSpec.h"
#include <io.h>
#include <sys/stat.h>
#pragma comment(lib, "CheckSpec.lib")

/* pictures in the tree: their places in `images` */
#define PICTURE_PART 0                  /* white */
#define PICTURE_BAD 1                   /* red: not reached */
#define PICTURE_GOOD 2                  /* green: reached */
#define PICTURE_ADVICE 3                /* white again: whether a recommendation is reached no picture says */

/* One of the two files the program writes, beside itself. */
class ResultFile {
public:
    HANDLE file;
    bool log;                           /* true: sh4.log; false: sh4_caps.dat */

    ResultFile() { file = NULL; }
    ~ResultFile() { close(); }
    void path(char *to);
    BOOL open(DWORD access, DWORD creation);
    BOOL create();
    void write(const void *from, DWORD size);
    void close();
};

/* The file's path: the program's folder and the name. */
// PC 0x004018f0
void ResultFile::path(char *to)
{
    char program[MAX_PATH] = "";
    char drive[4] = "";
    char folder[MAX_PATH] = "";

    GetModuleFileName(NULL, program, MAX_PATH);
    _splitpath(program, drive, folder, NULL, NULL);
    strcpy(to, drive);
    strcat(to, folder);
    if (log) strcat(to, "sh4.log");
    else strcat(to, "sh4_caps.dat");
}

// PC 0x00401a40
BOOL ResultFile::open(DWORD access, DWORD creation)
{
    char name[MAX_PATH] = "";

    path(name);
    file = CreateFile(name, access, access == GENERIC_READ ? FILE_SHARE_READ : 0, NULL, creation, 0, NULL);
    return file != INVALID_HANDLE_VALUE;
}

/* Makes the file new. If Windows refuses, it may be marked as read-only: the mark is taken off and it is tried once more. */
// PC 0x00401ad0
BOOL ResultFile::create()
{
    BOOL ok = open(GENERIC_READ | GENERIC_WRITE, CREATE_ALWAYS);

    if (GetLastError() == ERROR_ACCESS_DENIED) {
        char name[MAX_PATH] = "";
        path(name);
        _chmod(name, _S_IWRITE);
        return open(GENERIC_READ | GENERIC_WRITE, CREATE_ALWAYS);
    }
    return ok;
}

/* expanded where it is called; the program has no function of its own for it. ORDER: between create and close */
void ResultFile::write(const void *from, DWORD size)
{
    DWORD written = 0;
    WriteFile(file, from, size, &written, NULL);
}

// PC 0x00401e20
void ResultFile::close()
{
    if (file && file != INVALID_HANDLE_VALUE) {
        CloseHandle(file);
        file = NULL;
    }
}

/* ---------------------------------------------------------------- the window */

class CAboutDlg : public CDialog {
public:
    CAboutDlg() : CDialog(CAboutDlg::IDD) {}
    enum { IDD = IDD_ABOUTBOX };
protected:
    virtual void DoDataExchange(CDataExchange *exchange) { CDialog::DoDataExchange(exchange); }
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()

// PC 0x004023c0
Csh4checkDlg::Csh4checkDlg(CWnd *parent) : CDialog(Csh4checkDlg::IDD, parent)
{
    icon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

// PC 0x00401e60
void Csh4checkDlg::DoDataExchange(CDataExchange *exchange)
{
    CDialog::DoDataExchange(exchange);
    DDX_Control(exchange, IDC_TREE, tree);
    DDX_Control(exchange, IDC_TEXT, text);
}

BEGIN_MESSAGE_MAP(Csh4checkDlg, CDialog)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_NOTIFY(TVN_SELCHANGED, IDC_TREE, OnSelchangedTree)
END_MESSAGE_MAP()

// PC 0x00403ab0
BOOL Csh4checkDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    SetIcon(icon, TRUE);
    SetIcon(icon, FALSE);
    check();
    return TRUE;
}

/* The "about" box can be opened only by this command, and nothing adds it to the window's menu. */
// PC 0x00401ea0
void Csh4checkDlg::OnSysCommand(UINT command, LPARAM lparam)
{
    if ((command & 0xfff0) == IDM_ABOUTBOX) {
        CAboutDlg about;
        about.DoModal();
    } else {
        CDialog::OnSysCommand(command, lparam);
    }
}

/* Made small, the window shows its icon. */
// PC 0x00401f30
void Csh4checkDlg::OnPaint()
{
    if (IsIconic()) {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int width = GetSystemMetrics(SM_CXICON);
        int height = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - width + 1) / 2;
        int y = (rect.Height() - height + 1) / 2;
        dc.DrawIcon(x, y, icon);
    } else {
        CDialog::OnPaint();
    }
}

// PC 0x00401bb0
HCURSOR Csh4checkDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(icon);
}

/* Another line of the tree was chosen: its text goes into the field below. */
// PC 0x004024a0
void Csh4checkDlg::OnSelchangedTree(NMHDR *header, LRESULT *result)
{
    CString shown;

    texts.Lookup(tree.GetSelectedItem(), shown);
    text.SetWindowText(shown);
    *result = 0;
}

/* ---------------------------------------------------------------- the check */

/* The limits lie a little below the numbers in the texts: 990 for 1000 MHz, 250 for 256 MB, 28 for 32 MB on the card. */
// PC 0x00402680
void Csh4checkDlg::check()
{
    images.Create(16, 16, ILC_COLOR8, 0, 5);
    CBitmap picture;
    picture.LoadBitmap(IDB_WHITE);
    images.Add(&picture, RGB(0, 0, 0));
    picture.DeleteObject();
    picture.LoadBitmap(IDB_BAD);
    images.Add(&picture, RGB(0, 0, 0));
    picture.DeleteObject();
    picture.LoadBitmap(IDB_GOOD);
    images.Add(&picture, RGB(0, 0, 0));
    picture.DeleteObject();
    picture.LoadBitmap(IDB_WHITE);
    images.Add(&picture, RGB(0, 0, 0));
    picture.DeleteObject();
    tree.SetImageList(&images, TVSIL_NORMAL);

    CString line, about;
    HTREEITEM part, item;

    CheckCpuResult cpu = { sizeof cpu };
    CheckDirectXResult directx = { sizeof directx };
    CheckMemoryResult memory = { sizeof memory };
    CheckVideoResult video = { sizeof video };
    CheckOSResult os = { sizeof os };
    CheckCtrlResult control = { sizeof control };
    CheckSoundResult sound = { sizeof sound };

    CheckCPU(&cpu);
    CheckDirectX(&directx);
    CheckMemory(&memory);
    CheckOS(&os);
    if (!directx.no_dsetup && LOWORD(directx.version) * 10 + HIWORD(directx.revision) >= 81) {
        CheckVideoAccelerator(&video);
        CheckCtrl(&control);
        CheckSoundDevice(&sound);
    }

    {
        ResultFile file;
        file.log = true;
        if (file.create()) {
            about.Format("CPU\r\n\tMHz:%2.2fGHz\r\n\tProcessorNameString:%s\r\n\r\n", cpu.mhz * 0.001f, cpu.name);
            file.write(about, about.GetLength());
            about.Format("DirectX\r\n\t%s\r\n\r\n", directx.text);
            file.write(about, about.GetLength());
            about.Format("Memory\r\n\tAvail:%dMB\r\n\tTotal:%dMB\r\n\r\n", memory.free >> 20, memory.total >> 20);
            file.write(about, about.GetLength());
            about.Format("OS\r\n\t%s\r\n\r\n", os.name);
            file.write(about, about.GetLength());
            about.Format("Video\r\n\tDescription:%s\r\n\tWHQL:%d\r\n\r\n", video.name, video.whql);
            file.write(about, about.GetLength());
            file.close();
        }
        file.log = false;
        if (file.create()) {
            file.write(&video.caps, sizeof video.caps);
            file.close();
        }
    }

    /* the processor */
    about = cpu.name;
    about.Trim();
    line.Format("CPU:  %s", about);
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    line = about.GetBuffer(0);
    about.Format("%s\r\n%s\r\n%d MHz\r\n%s%s%s", cpu.maker, line, cpu.mhz,
        cpu.mmx ? "MMX presented\r\n" : "", cpu.sse ? "SSE presented\r\n" : "", cpu.sse_works ? "SSE_FP presented\r\n" : "");
    texts.SetAt(part, about);

    int reached = cpu.mhz < 990 ? PICTURE_BAD : PICTURE_GOOD;
    item = tree.InsertItem("Requirement:     1000 MHz or higher", reached, reached, part);
    about.Format("%s%s%s%s", cpu.mhz < 990 ? "CPU frequency low than 1000 MHz\r\n" : "", cpu.mmx ? "" : "MMX not presented\r\n",
        cpu.sse ? "" : "SSE not presented\r\n", cpu.sse_works ? "" : "SSE_FP not presented\r\n");
    if (about.IsEmpty()) about = cpu.name;
    texts.SetAt(item, about);

    item = tree.InsertItem("Recommendation:  2000MHz(2GHz) or higher", PICTURE_ADVICE, PICTURE_ADVICE, part);
    tree.EnsureVisible(item);
    about.Format("%s%s%s%s", cpu.mhz < 1990 ? "CPU frequency low than 2000 MHz\r\n" : "", cpu.mmx ? "" : "MMX not presented\r\n",
        cpu.sse ? "" : "SSE not presented\r\n", cpu.sse_works ? "" : "SSE_FP not presented\r\n");
    if (about.IsEmpty()) about = cpu.name;
    texts.SetAt(item, about);

    /* memory */
    line.Format("Memory: %dMB  (%d%% Free)", memory.total >> 20, (int)((float)memory.free / (float)memory.total * 100.0f));
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    about.Format("Total:  %d MB\r\nUsed:  %d MB", memory.total >> 20, (memory.total - memory.free) >> 20);
    texts.SetAt(part, about);
    reached = memory.total < 250 * 1024 * 1024 ? PICTURE_BAD : PICTURE_GOOD;
    item = tree.InsertItem("Requirement:     256MB or higher", reached, reached, part);
    texts.SetAt(item, "256MB require at least");
    item = tree.InsertItem("Recommendation:  512MB or higher", PICTURE_ADVICE, PICTURE_ADVICE, part);
    tree.EnsureVisible(item);
    texts.SetAt(item, "Recommend 512MB or higher");

    /* DirectX */
    CString vertex, pixel;
    float number;
    number = LOBYTE(video.vertex_shader);
    number = number * 0.1f + HIBYTE(video.vertex_shader);
    vertex.Format("%1.1f", number);
    number = HIBYTE(video.pixel_shader) + LOBYTE(video.pixel_shader) * 0.1f;
    pixel.Format("%1.1f", number);
    line.Format("DirectX: %d.%d", LOWORD(directx.version), HIWORD(directx.revision));
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    texts.SetAt(part, directx.text);
    reached = LOWORD(directx.version) * 10 + HIWORD(directx.revision) >= 81 ? PICTURE_GOOD : PICTURE_BAD;
    item = tree.InsertItem("Requirement:     8.1b or higher", reached, reached, part);
    texts.SetAt(item, "DirectX 8.1b require at least");
    item = tree.InsertItem("Recommendation:  9.0b or higher", PICTURE_ADVICE, PICTURE_ADVICE, part);
    tree.EnsureVisible(item);
    texts.SetAt(item, "Recommend DirectX 9.0b or higher");

    /* Windows */
    line.Format("OS: %s", os.name);
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    texts.SetAt(part, os.name);
    /* Windows 98 and its second edition are both 4.10, 50 here, so the first edition passes too. 95 is 40; Windows 2000 is 50, NT 4 is 40 */
    if (os.nt) reached = os.version < 50 ? PICTURE_BAD : PICTURE_GOOD;
    else reached = os.version < 42 ? PICTURE_BAD : PICTURE_GOOD;
    item = tree.InsertItem("Requirement:     Windows98SE or higher", reached, reached, part);
    texts.SetAt(item, "Windows98SE require at least");
    item = tree.InsertItem("Recommendation:  WindowsXP or higher", PICTURE_ADVICE, PICTURE_ADVICE, part);
    texts.SetAt(item, "Recommend WindowsXP or higher");
    tree.EnsureVisible(item);

    /* the video card */
    line.Format("Video: %s%s", video.name, video.whql ? " (WHQL)" : "");
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    reached = PICTURE_BAD;
    if (video.vertex_shader >= 0x101 && video.pixel_shader >= 0x101 && video.has_stencil && video.has_dxt1 && video.has_dxt3 && video.has_dxt5) reached = PICTURE_GOOD;
    about.Format("%s\r\n%d MB VRAM\r\nVertexShader: %s\r\nPixelShader: %s\r\n%s%s%s", video.name, video.memory >> 20, vertex, pixel,
        video.has_stencil ? "D3DFMT_D24S8 presented\r\n" : "", video.has_dxt1 ? "D3DFMT_DXT1 presented\r\n" : "", video.has_dxt3 ? "D3DFMT_DXT3 presented\r\n" : "");
    texts.SetAt(part, about);
    item = tree.InsertItem("Requirement:     Nvidia GeForce3 Ti or higher", reached, reached, part);
    tree.EnsureVisible(item);
    about.Format("%s%s%s%s%s%s", (video.memory >> 20) > 27 ? "" : "VRAM less than 32MB\r\n",
        video.vertex_shader >= 0x101 ? "" : "Hardware VertexShader 1.1 not presented\r\n", video.pixel_shader >= 0x101 ? "" : "Hardware PixelShader 1.1 not presented\r\n",
        video.has_stencil ? "" : "D3DFMT_D24S8 not presented\r\n", video.has_dxt1 ? "" : "D3DFMT_DXT1 not presented\r\n", video.has_dxt3 ? "" : "D3DFMT_DXT3 not presented\r\n");
    if (about.IsEmpty()) about = video.name;
    texts.SetAt(item, about);
    item = tree.InsertItem("Recommendation:     Nvidia GeForce4 Ti or higher", PICTURE_ADVICE, PICTURE_ADVICE, part);
    tree.EnsureVisible(item);
    about.Format("%s%s%s%s%s%s", (video.memory >> 20) > 123 ? "" : "VRAM less than 128MB\r\n",
        video.vertex_shader >= 0x101 ? "" : "Hardware VertexShader 1.1 not presented\r\n", video.pixel_shader >= 0x101 ? "" : "Hardware PixelShader 1.1 not presented\r\n",
        video.has_stencil ? "" : "D3DFMT_D24S8 not presented\r\n", video.has_dxt1 ? "" : "D3DFMT_DXT1 not presented\r\n", video.has_dxt3 ? "" : "D3DFMT_DXT3 not presented\r\n");
    if (about.IsEmpty()) about = video.name;
    texts.SetAt(item, about);

    /* keyboard and game controllers */
    line.Format("Input: %s%s", control.keyboard ? "Keyboard" : "Not found (DirectInput)", control.pad ? " & GamePad" : "");
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    about.Format("%s%s", control.keyboard ? "KeyBoard presented\r\n" : "", control.pad ? "GamePad presented\r\n" : "");
    if (about.IsEmpty()) about = "Keyboard & GamePad not found";
    texts.SetAt(part, about);
    reached = control.keyboard ? PICTURE_GOOD : PICTURE_BAD;
    item = tree.InsertItem("Requirement:     Keyboard (DirectInput)", reached, reached, part);
    tree.EnsureVisible(item);
    about.Format("%s", control.keyboard ? "KeyBoard presented\r\n" : "KeyBoard not found\r\n");
    texts.SetAt(item, about);
    item = tree.InsertItem("Recommendation:     Keyboard & GamePad (DirectInput)", PICTURE_ADVICE, PICTURE_ADVICE, part);
    tree.EnsureVisible(item);
    about.Format("%s%s", control.keyboard ? "" : "KeyBoard not found\r\n", control.pad ? "" : "GamePad not found\r\n");
    if (about.IsEmpty()) about = "Keyboard & GamePad presented\r\n";
    texts.SetAt(item, about);

    /* sound */
    line.Format("Sound: %s", sound.found ? "Yes" : "No");
    part = tree.InsertItem(line, PICTURE_PART, PICTURE_PART);
    about.Format("%s", sound.found ? "SoundCard presented\r\n" : "SoundCard not found");
    texts.SetAt(part, about);
    reached = sound.found ? PICTURE_GOOD : PICTURE_BAD;
    item = tree.InsertItem("Requirement:     Sound Card (DirectSound)", reached, reached, part);
    tree.EnsureVisible(item);
    about.Format("%s", sound.found ? "SoundCard presented\r\n" : "SoundCard not found\r\n");
    texts.SetAt(item, about);

    /* the tree was unfolded down to its end; back to the top */
    tree.EnsureVisible(tree.GetChildItem(NULL));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
