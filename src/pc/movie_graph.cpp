/* pc/movie_graph.cpp (folder and file name ours, and all names but those from Microsoft's sample): the films' chain of DirectShow filters, 0x413090 to 0x413ba9. No prototype.

   A film (m_00.pac ...) is an MPEG-1 file. Windows' own filters read, split and decode it; the last filter is Konami's and copies each
   picture into one of two textures' memory, which movie.cpp then draws. The chain:
       file source -> MPEG-1 splitter -> MPEG video decoder -> CTextureRenderer
                                      -> MPEG audio decoder -> DirectSound renderer        (only when sound is on)
   The code is a changed copy of Microsoft's sample "Texture3D" (DirectX 8 SDK): CTextureRenderer, its class identifier and the comments
   marked "sample" are from there; the search for a pin is the one of DirectShow's documentation. The classes it is built on are declared
   in pc_dshow_base.h, which says how far the game confirms them.

   // FLAGS /GX: movieGraphOpen has the frame that frees the new filter's memory if its constructor throws. */
// FLAGS /GX
#include <stdlib.h>
#include <string.h>
#include "pc_dshow_base.h"
#include "pc_movie.h"
#include "pc_sound.h"
extern "C" {
#include "pc_preload.h"
}

#define MOVIE_W 640
#define MOVIE_H 480

/* sample: "Define GUID for Texture Renderer" */
struct __declspec(uuid("{71771540-2017-11cf-ae26-0020afd79767}")) CLSID_TextureRenderer;

class CTextureRenderer : public CBaseVideoRenderer {
public:
    CTextureRenderer(LPUNKNOWN pUnk, HRESULT *phr);
    ~CTextureRenderer();
    HRESULT CheckMediaType(const CMediaType *pmt);      /* sample: "Format acceptable?" */
    HRESULT SetMediaType(const CMediaType *pmt);        /* sample: "Video format notification" */
    HRESULT DoRenderSample(IMediaSample *pMediaSample); /* sample: "New video sample" */

    LONG m_lVidWidth;                   /* 160 sample's three; the game only sets the first two */
    LONG m_lVidHeight;                  /* 164 */
    LONG m_lVidPitch;                   /* 168 */
    BYTE *picture[2];                   /* 16c Konami's: the memory of movie.cpp's two textures */
    int current;                        /* 174 the picture the next sample goes to */
    int ready;                          /* 178 1: `current` holds a new picture that movie.cpp has not taken yet */
};                                      /* 0x180 bytes */

struct MovieGraph {
    IGraphBuilder *graph;               /* 00 */
    IBaseFilter *source;                /* 04 */
    IBaseFilter *splitter;              /* 08 */
    IBaseFilter *audio_codec;           /* 0c only when sound is on */
    IBaseFilter *video_codec;           /* 10 */
    IBaseFilter *sound_out;             /* 14 only when sound is on */
    IBasicAudio *audio;                 /* 18 only when sound is on */
    CComPtr<IBaseFilter> renderer_filter;       /* 1c sample: "Texture Renderer Filter" */
    CTextureRenderer *renderer;         /* 20 the same object */
    IMediaControl *control;             /* 24 */
    IMediaEvent *event;                 /* 28 */
    IMediaPosition *position;           /* 2c */
};                                      /* 0x30 bytes */

static HRESULT connectFilters(MovieGraph *movie);
static IPin *GetPin(IBaseFilter *pFilter, PIN_DIRECTION PinDir);
static IPin *GetPinByName(IBaseFilter *pFilter, PIN_DIRECTION PinDir, const char *pin_name);

// PC 0x00413090
HRESULT __stdcall movieGraphRun(MovieGraph *movie) { return movie->control->Run(); }

// PC 0x004130a0
HRESULT __stdcall movieGraphStop(MovieGraph *movie) { return movie->control->Stop(); }

/* the graph's next message; 0 if there is none */
// PC 0x004130b0
HRESULT __stdcall movieGraphGetEvent(MovieGraph *movie, long *code)
{
    long event_code;
    LONG_PTR param1, param2;
    HRESULT hr = movie->event->GetEvent(&event_code, &param1, &param2, 0);

    if (SUCCEEDED(hr)) {
        hr = movie->event->FreeEventParams(event_code, param1, param2);
        *code = event_code;
    } else {
        *code = 0;
    }
    return hr;
}

// PC 0x00413110
int __stdcall movieGraphIsOver(MovieGraph *movie)
{
    long code;
    movieGraphGetEvent(movie, &code);
    return code == EC_COMPLETE;
}

// PC 0x00413130
void movieGraphSetVolume(MovieGraph *movie, long volume)
{
    if (sound_on) movie->audio->put_Volume(volume);
}

// PC 0x00413150
double movieGraphGetTime(MovieGraph *movie)
{
    REFTIME time;
    movie->position->get_CurrentPosition(&time);
    return time;
}

/* Returns which picture is new, or -1; with wait above 0 the last one again instead of -1. The filter fills one picture and drops what comes
   next, until this function takes it; then it fills the other. */
// PC 0x00413170
int movieGraphGetPicture(MovieGraph *movie, int wait)
{
    if (movie->renderer->ready == 1) {
        movie->renderer->current ^= 1;
        movie->renderer->ready = 0;
        return movie->renderer->current ^ 1;
    }
    if (wait > 0) return movie->renderer->current ^ 1;
    return -1;
}

// PC 0x004131c0
void movieGraphSetPictures(MovieGraph *movie, BYTE *pictures[2])
{
    movie->renderer->picture[0] = pictures[0];
    movie->renderer->picture[1] = pictures[1];
}

// PC 0x00413ac0
MovieGraph *movieGraphNew(void)
{
    MovieGraph *movie = new MovieGraph;

    memset(movie, 0, sizeof(MovieGraph));
    movie->control = NULL;
    movie->event = NULL;
    movie->audio = NULL;
    movie->position = NULL;
    movie->video_codec = NULL;
    movie->audio_codec = NULL;
    movie->splitter = NULL;
    movie->source = NULL;
    movie->sound_out = NULL;
    movie->graph = NULL;
    return movie;
}

// PC 0x00413b10
HRESULT __stdcall movieGraphDelete(MovieGraph *movie)
{
    if (movie->control) movie->control->Release();
    if (movie->event) movie->event->Release();
    if (movie->audio) movie->audio->Release();
    if (movie->position) movie->position->Release();
    if (movie->video_codec) movie->video_codec->Release();
    if (movie->audio_codec) movie->audio_codec->Release();
    if (movie->splitter) movie->splitter->Release();
    if (movie->source) movie->source->Release();
    if (movie->sound_out) movie->sound_out->Release();
    if (movie->graph) movie->graph->Release();
    delete movie;
    return S_OK;
}

/* Makes the filters and the chain for one file. Only the last step's result and a missing source filter count as failure. */
// PC 0x00413880
HRESULT __stdcall movieGraphOpen(MovieGraph *movie, const char *path)
{
    HRESULT hr;
    WCHAR wide_path[MAX_PATH];

    CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, IID_IGraphBuilder, (void **)&movie->graph);
    CoCreateInstance(CLSID_MPEG1Splitter, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void **)&movie->splitter);
    if (sound_on) CoCreateInstance(CLSID_CMpegAudioCodec, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void **)&movie->audio_codec);
    CoCreateInstance(CLSID_CMpegVideoCodec, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void **)&movie->video_codec);
    if (sound_on) {
        CoCreateInstance(CLSID_DSoundRender, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void **)&movie->sound_out);
        movie->graph->QueryInterface(IID_IBasicAudio, (void **)&movie->audio);
    }
    movie->renderer = new CTextureRenderer(NULL, &hr);
    movie->renderer_filter = movie->renderer;
    MultiByteToWideChar(CP_ACP, 0, path, -1, wide_path, MAX_PATH);
    hr = movie->graph->AddSourceFilter(wide_path, NULL, &movie->source);
    hr = movie->graph->AddFilter(movie->splitter, NULL);
    if (sound_on) hr = movie->graph->AddFilter(movie->audio_codec, NULL);
    hr = movie->graph->AddFilter(movie->video_codec, NULL);
    if (sound_on) hr = movie->graph->AddFilter(movie->sound_out, NULL);
    hr = movie->graph->AddFilter(movie->renderer_filter, NULL);
    hr = movie->graph->QueryInterface(IID_IMediaControl, (void **)&movie->control);
    hr = movie->graph->QueryInterface(IID_IMediaEvent, (void **)&movie->event);
    hr = movie->graph->QueryInterface(IID_IMediaPosition, (void **)&movie->position);
    if (!movie->source) return -1;
    return connectFilters(movie);
}

/* Joins the filters' pins. On an error the two pins just asked for keep their references. */
// PC 0x004136f0
static HRESULT connectFilters(MovieGraph *movie)
{
    HRESULT hr;
    IPin *out, *in;

    out = GetPin(movie->source, PINDIR_OUTPUT);
    in = GetPin(movie->splitter, PINDIR_INPUT);
    hr = movie->graph->Connect(out, in);
    if (FAILED(hr)) return hr;
    in->Release();
    out->Release();
    if (sound_on) {
        out = GetPinByName(movie->splitter, PINDIR_OUTPUT, "Audio");
        in = GetPin(movie->audio_codec, PINDIR_INPUT);
        hr = movie->graph->Connect(out, in);
        if (FAILED(hr)) return hr;
        in->Release();
        out->Release();
    }
    out = GetPinByName(movie->splitter, PINDIR_OUTPUT, "Video");
    in = GetPin(movie->video_codec, PINDIR_INPUT);
    hr = movie->graph->Connect(out, in);
    if (FAILED(hr)) return hr;
    in->Release();
    out->Release();
    if (sound_on) {
        out = GetPin(movie->audio_codec, PINDIR_OUTPUT);
        in = GetPin(movie->sound_out, PINDIR_INPUT);
        hr = movie->graph->Connect(out, in);
        if (FAILED(hr)) return hr;
        in->Release();
        out->Release();
    }
    out = GetPin(movie->video_codec, PINDIR_OUTPUT);
    in = GetPin(movie->renderer_filter, PINDIR_INPUT);
    hr = movie->graph->Connect(out, in);
    if (FAILED(hr)) return hr;
    in->Release();
    out->Release();
    return hr;
}

/* A filter's first pin of one direction: GetPin of DirectShow's documentation, with its names. Konami's addition reads each pin's name,
   which this function then does not use. */
// PC 0x004131f0
static IPin *GetPin(IBaseFilter *pFilter, PIN_DIRECTION PinDir)
{
    BOOL bFound = FALSE;
    IEnumPins *pEnum;
    IPin *pPin;

    pFilter->EnumPins(&pEnum);
    while (pEnum->Next(1, &pPin, 0) == S_OK) {
        PIN_DIRECTION PinDirThis;
        LPWSTR id;
        char name[256];
        pPin->QueryDirection(&PinDirThis);
        pPin->QueryId(&id);
        WideCharToMultiByte(CP_ACP, 0, id, -1, name, sizeof name, NULL, NULL);
        CoTaskMemFree(id);
        if (bFound = (PinDir == PinDirThis)) break;
        pPin->Release();
    }
    pEnum->Release();
    return bFound ? pPin : 0;
}

/* The same, and the pin must have this name: the splitter's outputs are "Video" and "Audio".
   BUG (original): if none has it, but the last pin has the right direction, that pin is returned, already released. It does not happen here:
   each of the 14 films has picture and sound. */
// PC 0x00413300
static IPin *GetPinByName(IBaseFilter *pFilter, PIN_DIRECTION PinDir, const char *pin_name)
{
    BOOL bFound = FALSE;
    IEnumPins *pEnum;
    IPin *pPin;

    pFilter->EnumPins(&pEnum);
    while (pEnum->Next(1, &pPin, 0) == S_OK) {
        PIN_DIRECTION PinDirThis;
        LPWSTR id;
        char name[256];
        pPin->QueryDirection(&PinDirThis);
        pPin->QueryId(&id);
        WideCharToMultiByte(CP_ACP, 0, id, -1, name, sizeof name, NULL, NULL);
        CoTaskMemFree(id);
        if ((bFound = (PinDir == PinDirThis)) && strcmp(name, pin_name) == 0) break;
        pPin->Release();
    }
    pEnum->Release();
    return bFound ? pPin : 0;
}

// PC 0x00413450
CTextureRenderer::CTextureRenderer(LPUNKNOWN pUnk, HRESULT *phr)
    : CBaseVideoRenderer(__uuidof(CLSID_TextureRenderer), NAME("Texture Renderer"), pUnk, phr)
{
    *phr = S_OK;
    picture[1] = NULL;
    picture[0] = NULL;
    current = 0;
    ready = 0;
}

// PC 0x00413500
CTextureRenderer::~CTextureRenderer()
{
}

/* sample: "Only accept RGB24"; the game takes 32 bits */
// PC 0x00413530
HRESULT CTextureRenderer::CheckMediaType(const CMediaType *pmt)
{
    HRESULT hr = E_FAIL;
    if (*pmt->FormatType() != FORMAT_VideoInfo) return E_INVALIDARG;
    if (IsEqualGUID(*pmt->Type(), MEDIATYPE_Video) && IsEqualGUID(*pmt->Subtype(), MEDIASUBTYPE_RGB32)) hr = S_OK;
    return hr;
}

// PC 0x00413590
HRESULT CTextureRenderer::SetMediaType(const CMediaType *pmt)
{
    VIDEOINFO *pviBmp = (VIDEOINFO *)pmt->Format();
    m_lVidWidth = pviBmp->bmiHeader.biWidth;
    m_lVidHeight = abs(pviBmp->bmiHeader.biHeight);
    return S_OK;
}

/* One decoded picture: its lines come bottom first, so they are copied one by one from the texture's last line upwards. Nothing is copied
   while the picture before has not been taken. The size is fixed, whatever SetMediaType was told. */
// PC 0x004135c0
HRESULT CTextureRenderer::DoRenderSample(IMediaSample *pSample)
{
    if (ready != 1) {
        BYTE *pBmpBuffer;
        BYTE *line;
        int y;
        pSample->GetPointer(&pBmpBuffer);
        line = picture[current] + (MOVIE_H - 1) * MOVIE_W * 4;
        for (y = 0; y < MOVIE_H; y++) {
            memCopyFast(line, pBmpBuffer, MOVIE_W * 4);
            line -= MOVIE_W * 4;
            pBmpBuffer += MOVIE_W * 4;
        }
        ready = 1;
    }
    return S_OK;
}

/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
