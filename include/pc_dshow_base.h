/* Microsoft's classes the films' last filter is built on, declared as far as the game's bytes need them. C++ only.

   The filter (src/pc/movie_graph.cpp) is a changed copy of the sample "Texture3D" of the DirectX 8 SDK. That sample stands on the SDK's
   "DirectShow base classes" (headers streams.h, combase.h, mtype.h, amfilter.h, renbase.h; library strmbase.lib) and on ATL's CComPtr
   (atlbase.h of Visual Studio .NET 2002). The declarations below are Microsoft's: names, order and types; the
   comments are ours. The base classes are published by Microsoft under the MIT license (github.com/microsoft/Windows-classic-samples,
   Samples/Win7Samples/multimedia/directshow/baseclasses); its notice stands at the end of this comment. For the ATL part names and order
   are ATL's; only what the game's bytes need is written here. The library's code itself is in the game at about
   0x5af0d0 to 0x5b3ab0 and is not decompiled (docs/standard.md, 5).

   They were checked against the real headers: src/pc/movie_graph.cpp compiled with Microsoft's streams.h (DirectX 8.1 SDK) and atlbase.h
   in place of this file gives the same code in each of the 45 functions that have the same name there. The link tools do exactly that where the
   SDK is present (tools/link/libs.py, REAL_HEADERS).

   What the game confirms of these declarations:
   - sizes: CBaseFilter ends at 0x50, CBaseRenderer at 0xe0 (there IQualProp's table pointer stands), CBaseVideoRenderer at 0x160 (there
     the filter's own variables begin). The lists of variables below give exactly these.
   - the order of the virtual functions: the filter's table at 0x5b7600 has 49 entries, as declared here, and every entry that can be told
     apart is in its place: the destructor (3), GetPinCount, which returns 1 (6), GetSetupData, which returns 0 (8), the empty
     OnReceiveFirstSample (13), the empty OnWaitStart, OnWaitEnd, PrepareRender (18 to 20), Active, which returns 0 (29), and the filter's own
     SetMediaType (36), DoRenderSample (43), CheckMediaType (44).
   - the arguments: each of the 49 functions, and each of the last 12 of the table for IBaseFilter at 0x5b75c0 (its first three only hand on to the
     owner), takes as many bytes of arguments from the stack as its declaration here says (read from the `ret` of the game's code at each entry).
   - src/pc/movie_graph.cpp, built on these declarations, is identical to the game, with its five tables of virtual functions.
   Not confirmed: which library function stands at each of the other entries (their code was not read further), and the names of variables.

   Microsoft's notice for the base classes:
     The MIT License (MIT)
     Copyright (c) Microsoft Corporation
     Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the
     "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish,
     distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to
     the following conditions:
     The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
     THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
     MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR
     ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH
     THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. */
#ifndef PC_DSHOW_BASE_H
#define PC_DSHOW_BASE_H
#include <dshow.h>

/* ---------------------------------------------------------------- combase.h */
#define NAME(x) NULL                    /* names of objects exist only in debug builds */

class CBaseObject {                     /* counts objects; no variables of its own in a release build */
public:
    CBaseObject(const TCHAR *pName);
    ~CBaseObject();
};

struct INonDelegatingUnknown {
    virtual HRESULT STDMETHODCALLTYPE NonDelegatingQueryInterface(REFIID riid, void **ppv) = 0;
    virtual ULONG STDMETHODCALLTYPE NonDelegatingAddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE NonDelegatingRelease() = 0;
};

class __declspec(novtable) CUnknown : public INonDelegatingUnknown, public CBaseObject {
private:
    const LPUNKNOWN m_pUnknown;         /* 04 */
protected:
    volatile LONG m_cRef;               /* 08 */
public:
    CUnknown(const TCHAR *pName, LPUNKNOWN pUnk);
    virtual ~CUnknown() {}
    LPUNKNOWN GetOwner() const { return m_pUnknown; }
    STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void **ppv);
    STDMETHODIMP_(ULONG) NonDelegatingAddRef();
    STDMETHODIMP_(ULONG) NonDelegatingRelease();
};                                      /* 0x0c bytes */

/* the three functions every COM interface begins with, handed on to the object's owner */
#define DECLARE_IUNKNOWN \
    STDMETHODIMP QueryInterface(REFIID riid, void **ppv) { return GetOwner()->QueryInterface(riid, ppv); } \
    STDMETHODIMP_(ULONG) AddRef() { return GetOwner()->AddRef(); } \
    STDMETHODIMP_(ULONG) Release() { return GetOwner()->Release(); }

/* ---------------------------------------------------------------- wxutil.h, reftime.h, mtype.h */
class CCritSec { CRITICAL_SECTION m_CritSec; };         /* 0x18 bytes */
class CAMEvent { protected: HANDLE m_hEvent; };          /* 4 bytes */
class CRefTime { public: REFERENCE_TIME m_time; };

class CMediaType : public _AMMediaType {
public:
    const GUID *Type() const { return &majortype; }
    const GUID *Subtype() const { return &subtype; }
    BYTE *Format() const { return pbFormat; }
    const GUID *FormatType() const { return &formattype; }
};

/* ---------------------------------------------------------------- amfilter.h */
class CBasePin;
struct _AMOVIESETUP_FILTER;            /* a filter's data for the registry (combase.h); never looked into here */
typedef _AMOVIESETUP_FILTER *LPAMOVIESETUP_FILTER;

class __declspec(novtable) CBaseFilter : public CUnknown, public IBaseFilter, public IAMovieSetup {
protected:
    FILTER_STATE m_State;               /* 14 */
    IReferenceClock *m_pClock;          /* 18 */
    CRefTime m_tStart;                  /* 20 */
    CLSID m_clsid;                      /* 28 */
    CCritSec *m_pLock;                  /* 38 */
    WCHAR *m_pName;                     /* 3c */
    IFilterGraph *m_pGraph;             /* 40 */
    IMediaEventSink *m_pSink;           /* 44 */
    LONG m_PinVersion;                  /* 48 */
public:
    CBaseFilter(const TCHAR *pName, LPUNKNOWN pUnk, CCritSec *pLock, REFCLSID clsid);
    ~CBaseFilter();
    DECLARE_IUNKNOWN
    STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void **ppv);
    STDMETHODIMP GetClassID(CLSID *pClsID);
    STDMETHODIMP GetState(DWORD dwMSecs, FILTER_STATE *State);
    STDMETHODIMP SetSyncSource(IReferenceClock *pClock);
    STDMETHODIMP GetSyncSource(IReferenceClock **pClock);
    STDMETHODIMP Stop();
    STDMETHODIMP Pause();
    STDMETHODIMP Run(REFERENCE_TIME tStart);
    virtual HRESULT StreamTime(CRefTime &rtStream);                     /* 4 */
    STDMETHODIMP EnumPins(IEnumPins **ppEnum);
    STDMETHODIMP FindPin(LPCWSTR Id, IPin **ppPin);
    STDMETHODIMP QueryFilterInfo(FILTER_INFO *pInfo);
    STDMETHODIMP JoinFilterGraph(IFilterGraph *pGraph, LPCWSTR pName);
    STDMETHODIMP QueryVendorInfo(LPWSTR *pVendorInfo);
    virtual LONG GetPinVersion();                                       /* 5 */
    virtual int GetPinCount() = 0;                                      /* 6 */
    virtual CBasePin *GetPin(int n) = 0;                                /* 7 */
    STDMETHODIMP Register();
    STDMETHODIMP Unregister();
    virtual LPAMOVIESETUP_FILTER GetSetupData() { return NULL; }        /* 8 */
};                                      /* 0x50 bytes */

/* ---------------------------------------------------------------- renbase.h */
class CRendererPosPassThru;
class CRendererInputPin;

class CBaseRenderer : public CBaseFilter {
protected:
    CRendererPosPassThru *m_pPosition;  /* 50 */
    CAMEvent m_RenderEvent;             /* 54 */
    CAMEvent m_ThreadSignal;            /* 58 */
    CAMEvent m_evComplete;              /* 5c */
    BOOL m_bAbort;                      /* 60 */
    BOOL m_bStreaming;                  /* 64 */
    DWORD_PTR m_dwAdvise;               /* 68 */
    IMediaSample *m_pMediaSample;       /* 6c */
    BOOL m_bEOS;                        /* 70 */
    BOOL m_bEOSDelivered;               /* 74 */
    CRendererInputPin *m_pInputPin;     /* 78 */
    CCritSec m_InterfaceLock;           /* 7c */
    CCritSec m_RendererLock;            /* 94 */
    IQualityControl *m_pQSink;          /* ac */
    BOOL m_bRepaintStatus;              /* b0 */
    volatile BOOL m_bInReceive;         /* b4 */
    REFERENCE_TIME m_SignalTime;        /* b8 */
    UINT m_EndOfStreamTimer;            /* c0 */
    CCritSec m_ObjectCreationLock;      /* c4 */
public:
    CBaseRenderer(REFCLSID RenderClass, TCHAR *pName, LPUNKNOWN pUnk, HRESULT *phr);
    ~CBaseRenderer();
    virtual HRESULT GetMediaPositionInterface(REFIID riid, void **ppv); /* 9 */
    STDMETHODIMP NonDelegatingQueryInterface(REFIID, void **);
    virtual HRESULT SourceThreadCanWait(BOOL bCanWait);                 /* 10 */
    virtual HRESULT WaitForRenderTime();                                /* 11 */
    virtual HRESULT CompleteStateChange(FILTER_STATE OldState);         /* 12 */
    virtual void OnReceiveFirstSample(IMediaSample *pMediaSample) {}    /* 13 */
    virtual int GetPinCount();
    virtual CBasePin *GetPin(int n);
    STDMETHODIMP Stop();
    STDMETHODIMP Pause();
    STDMETHODIMP Run(REFERENCE_TIME StartTime);
    STDMETHODIMP GetState(DWORD dwMSecs, FILTER_STATE *State);
    STDMETHODIMP FindPin(LPCWSTR Id, IPin **ppPin);
    virtual void OnRenderStart(IMediaSample *pMediaSample);             /* 14 */
    virtual void OnRenderEnd(IMediaSample *pMediaSample);               /* 15 */
    virtual HRESULT OnStartStreaming() { return NOERROR; }              /* 16 */
    virtual HRESULT OnStopStreaming() { return NOERROR; }               /* 17 */
    virtual void OnWaitStart() {}                                       /* 18 */
    virtual void OnWaitEnd() {}                                         /* 19 */
    virtual void PrepareRender() {}                                     /* 20 */
    virtual BOOL ScheduleSample(IMediaSample *pMediaSample);            /* 21 */
    virtual HRESULT GetSampleTimes(IMediaSample *pMediaSample, REFERENCE_TIME *pStartTime, REFERENCE_TIME *pEndTime);       /* 22 */
    virtual HRESULT ShouldDrawSampleNow(IMediaSample *pMediaSample, REFERENCE_TIME *ptrStart, REFERENCE_TIME *ptrEnd);      /* 23 */
    virtual HRESULT SendEndOfStream();                                  /* 24 */
    virtual HRESULT ResetEndOfStream();                                 /* 25 */
    virtual HRESULT EndOfStream();                                      /* 26 */
    virtual HRESULT CancelNotification();                               /* 27 */
    virtual HRESULT ClearPendingSample();                               /* 28 */
    virtual HRESULT Active();                                           /* 29 */
    virtual HRESULT Inactive();                                         /* 30 */
    virtual HRESULT StartStreaming();                                   /* 31 */
    virtual HRESULT StopStreaming();                                    /* 32 */
    virtual HRESULT BeginFlush();                                       /* 33 */
    virtual HRESULT EndFlush();                                         /* 34 */
    virtual HRESULT BreakConnect();                                     /* 35 */
    virtual HRESULT SetMediaType(const CMediaType *pmt);                /* 36 */
    virtual HRESULT CompleteConnect(IPin *pReceivePin);                 /* 37 */
    virtual HRESULT PrepareReceive(IMediaSample *pMediaSample);         /* 38 */
    virtual HRESULT Receive(IMediaSample *pMediaSample);                /* 39 */
    virtual BOOL HaveCurrentSample();                                   /* 40 */
    virtual IMediaSample *GetCurrentSample();                           /* 41 */
    virtual HRESULT Render(IMediaSample *pMediaSample);                 /* 42 */
    virtual HRESULT DoRenderSample(IMediaSample *pMediaSample) = 0;     /* 43 */
    virtual HRESULT CheckMediaType(const CMediaType *) = 0;             /* 44 */
};                                      /* 0xe0 bytes */

class CBaseVideoRenderer : public CBaseRenderer, public IQualProp, public IQualityControl {
protected:
    int m_nNormal;                      /* e8 */
    BOOL m_bSupplierHandlingQuality;    /* ec */
    int m_trThrottle;                   /* f0 */
    int m_trRenderAvg;                  /* f4 */
    int m_trRenderLast;                 /* f8 */
    int m_tRenderStart;                 /* fc */
    int m_trEarliness;                  /* 100 */
    int m_trTarget;                     /* 104 */
    int m_trWaitAvg;                    /* 108 */
    int m_trFrameAvg;                   /* 10c */
    int m_trDuration;                   /* 110 */
    REFERENCE_TIME m_trRememberStampForPerf;    /* 118 */
    int m_cFramesDropped;               /* 120 */
    int m_cFramesDrawn;                 /* 124 */
    LONGLONG m_iTotAcc;                 /* 128 */
    LONGLONG m_iSumSqAcc;               /* 130 */
    REFERENCE_TIME m_trLastDraw;        /* 138 */
    LONGLONG m_iSumSqFrameTime;         /* 140 */
    LONGLONG m_iSumFrameTime;           /* 148 */
    int m_trLate;                       /* 150 */
    int m_trFrame;                      /* 154 */
    int m_tStreamingStart;              /* 158 */
public:
    CBaseVideoRenderer(REFCLSID RenderClass, TCHAR *pName, LPUNKNOWN pUnk, HRESULT *phr);
    ~CBaseVideoRenderer();
    STDMETHODIMP SetSink(IQualityControl *piqc);
    STDMETHODIMP Notify(IBaseFilter *pSelf, Quality q);
    void OnRenderStart(IMediaSample *pMediaSample);
    void OnRenderEnd(IMediaSample *pMediaSample);
    void OnWaitStart();
    void OnWaitEnd();
    HRESULT OnStartStreaming();
    HRESULT OnStopStreaming();
    virtual void RecordFrameLateness(int trLate, int trFrame);          /* 45 */
    virtual void OnDirectRender(IMediaSample *pMediaSample);            /* 46 */
    virtual HRESULT ResetStreamingTimes();                              /* 47 */
    BOOL ScheduleSample(IMediaSample *pMediaSample);
    HRESULT ShouldDrawSampleNow(IMediaSample *pMediaSample, REFERENCE_TIME *ptrStart, REFERENCE_TIME *ptrEnd);
    virtual HRESULT SendQuality(REFERENCE_TIME trLate, REFERENCE_TIME trRealStream);    /* 48 */
    STDMETHODIMP JoinFilterGraph(IFilterGraph *pGraph, LPCWSTR pName);
    STDMETHODIMP get_FramesDroppedInRenderer(int *cFramesDropped);
    STDMETHODIMP get_FramesDrawn(int *pcFramesDrawn);
    STDMETHODIMP get_AvgFrameRate(int *piAvgFrameRate);
    STDMETHODIMP get_Jitter(int *piJitter);
    STDMETHODIMP get_AvgSyncOffset(int *piAvg);
    STDMETHODIMP get_DevSyncOffset(int *piDev);
    DECLARE_IUNKNOWN
    virtual STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, VOID **ppv);
};                                      /* 0x160 bytes */

/* ---------------------------------------------------------------- the keywords of ATL's reader of registry scripts
   They are in statreg.h, which atlbase.h brings in. Nothing in the game uses them. But the game's object of the films' filter has them, as every
   object that includes atlbase.h does: eight pointers at 0x5b7534 and their texts behind them, 84 bytes, at the start of that file's constants.
   Names, order and texts are ATL's (from knowledge of that header, like the rest here); the game's bytes confirm the eight texts and their order. */
#include <tchar.h>
const TCHAR* const szStringVal = _T("S");
const TCHAR* const multiszStringVal = _T("M");
const TCHAR* const szDwordVal = _T("D");
const TCHAR* const szBinaryVal = _T("B");
const TCHAR* const szValToken = _T("Val");
const TCHAR* const szForceRemove = _T("ForceRemove");
const TCHAR* const szNoRemove = _T("NoRemove");
const TCHAR* const szDelete = _T("Delete");

/* Not ATL's (docs/stand-ins.md): this compiler writes such a constant out only when the source mentions it, be it in an inline function
   nobody calls. In ATL the member functions of CRegParser and CRegObject mention them; those are not written here, this stands in. */
inline void AtlRegKeywords()
{
    (void)szStringVal; (void)multiszStringVal; (void)szDwordVal; (void)szBinaryVal;
    (void)szValToken; (void)szForceRemove; (void)szNoRemove; (void)szDelete;
}

/* ---------------------------------------------------------------- ATL's smart pointer: holds one reference to a COM object
   From atlbase.h of Visual Studio .NET 2002.
   The `throw()` is ATL's and shows in the game: with /GX this compiler does not put a function inline whose own inline callee promises not
   to throw, so the pointer's one-line constructor and destructor are real functions there (0x413860, 0x4136d0). */
inline IUnknown *AtlComPtrAssign(IUnknown **pp, IUnknown *lp)
{
    if (lp != NULL) lp->AddRef();
    if (*pp) (*pp)->Release();
    *pp = lp;
    return lp;
}

template <class T>
class CComPtrBase {
protected:
    CComPtrBase() throw() { p = NULL; }
public:
    ~CComPtrBase() throw() { if (p) p->Release(); }
    operator T *() const throw() { return p; }
    T *p;
};

template <class T>
class CComPtr : public CComPtrBase<T> {
public:
    CComPtr() throw() {}
    T *operator=(T *lp) throw() { return static_cast<T *>(AtlComPtrAssign((IUnknown **)&p, lp)); }
};
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
