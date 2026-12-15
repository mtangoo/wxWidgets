///////////////////////////////////////////////////////////////////////////////
// Name:        src/aui/tabart.cpp
// Purpose:     wxaui: wx advanced user interface - notebook-art
// Author:      Benjamin I. Williams
// Modified by: Jens Lody (moved from auibook.cpp in extra file)
// Created:     2012-03-21
// Copyright:   (C) Copyright 2006, Kirix Corporation, All Rights Reserved
// Licence:     wxWindows Library Licence, Version 3.1
///////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------------------
// headers
// ----------------------------------------------------------------------------

#include "wx/wxprec.h"


#if wxUSE_AUI

#ifndef WX_PRECOMP
    #include "wx/app.h"
    #include "wx/dc.h"
    #include "wx/dcclient.h"
    #include "wx/settings.h"
    #include "wx/bitmap.h"
    #include "wx/menu.h"
#endif

#include "wx/renderer.h"
#include "wx/aui/auibook.h"
#include "wx/aui/framemanager.h"
#include "wx/aui/dockart.h"

#ifdef __WXMAC__
#include "wx/osx/private.h"
#endif

#include "wx/private/aui.h"
#include "wx/private/colour.h"

// -- GUI helper classes and functions --

// these functions live in dockart.cpp -- they'll eventually
// be moved to a new utility cpp file

wxString wxAuiChopText(wxDC& dc, const wxString& text, int max_size);

// Create a "disabled" version of the given colour by adjusting its lightness
// in the direction depending on the theme.
static wxColour wxAuiDimColour(wxColour colour, int delta = 30)
{
    // We want to make light colours darker for dark themes and lighter for
    // light ones and vice versa for the dark colours, so start with the
    // default lightness of 100 and adjust it.
    const bool isDarkColour = colour.GetLuminance() < 0.5;

    int ialpha = 100;
    if ( isDarkColour != wxSystemSettings::GetAppearance().IsDark() )
        ialpha += delta;
    else
        ialpha -= delta;

    return colour.ChangeLightness(ialpha);
}

static void IndentPressedBitmap(wxWindow* wnd, wxRect* rect, int button_state)
{
    if (button_state & wxAUI_BUTTON_STATE_PRESSED)
    {
        rect->Offset(wnd->FromDIP(wxPoint(1, 1)));
    }
}

// -- bitmaps --

#ifdef wxHAS_SVG
    static const char* const left_bitmap_data = R"svg(
<svg version="1.0" xmlns="http://www.w3.org/2000/svg" width="16" height="16">
    <polygon points="3, 8 9, 3 9, 13" stroke="currentColor" fill="currentColor" stroke-width="0"/>
</svg>
)svg";

    static const char* const right_bitmap_data = R"svg(
<svg version="1.0" xmlns="http://www.w3.org/2000/svg" width="16" height="16">
    <polygon points="13, 8 7, 3 7, 13" stroke="currentColor" fill="currentColor" stroke-width="0"/>
</svg>
)svg";

    static const char* const list_bitmap_data = R"svg(
<svg version="1.0" xmlns="http://www.w3.org/2000/svg" width="16" height="16">
    <rect x="4.5" y="7" width="7" height="1" stroke="currentColor" fill="currentColor" stroke-width="0"/>
    <polygon points="4.5, 9 11.5 9 8, 13" stroke="currentColor" fill="currentColor" stroke-width="0"/>
</svg>
)svg";

    static const char* const unpin_bitmap_data = R"svg(
<svg version="1.0" xmlns="http://www.w3.org/2000/svg" width="16" height="16">
    <path d="M 7 5 v 6 v -1 h 6 v -1 h -6 h 6 v -3 h -6 v 2 h -4" stroke="currentColor" fill="none" stroke-width="1"/>
</svg>
)svg";
#else // !wxHAS_SVG
static const unsigned char left_bitmap_data[] = {
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe, 0x7f, 0xfe, 0x3f, 0xfe,
   0x1f, 0xfe, 0x0f, 0xfe, 0x1f, 0xfe, 0x3f, 0xfe, 0x7f, 0xfe, 0xff, 0xfe,
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static const unsigned char right_bitmap_data[] = {
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0xff, 0x9f, 0xff, 0x1f, 0xff,
   0x1f, 0xfe, 0x1f, 0xfc, 0x1f, 0xfe, 0x1f, 0xff, 0x9f, 0xff, 0xdf, 0xff,
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static const unsigned char list_bitmap_data[] = {
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
   0x0f, 0xf8, 0xff, 0xff, 0x0f, 0xf8, 0x1f, 0xfc, 0x3f, 0xfe, 0x7f, 0xff,
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static const unsigned char unpin_bitmap_data[] = {
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0xff, 0x3f, 0xe0,
   0xbf, 0xef, 0x87, 0xef, 0x3f, 0xe0, 0x3f, 0xe0, 0xbf, 0xff, 0xff, 0xff,
   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
#endif // wxHAS_SVG/!wxHAS_SVG

wxIMPLEMENT_ABSTRACT_CLASS(wxAuiTabArt, wxObject);
wxIMPLEMENT_ABSTRACT_CLASS(wxAuiTabArtBase, wxAuiTabArt);
wxIMPLEMENT_CLASS(wxAuiFlatTabArt, wxAuiTabArtBase);
wxIMPLEMENT_CLASS(wxAuiGenericTabArt, wxAuiTabArtBase);
wxIMPLEMENT_CLASS(wxAuiSimpleTabArt, wxAuiTabArtBase);

// wxAuiTabArt implementation

int wxAuiTabArt::GetButtonRect(
                         wxReadOnlyDC& WXUNUSED(dc),
                         wxWindow* WXUNUSED(wnd),
                         const wxRect& WXUNUSED(inRect),
                         int WXUNUSED(bitmapId),
                         int WXUNUSED(buttonState),
                         int WXUNUSED(orientation),
                         wxRect* WXUNUSED(outRect))
{
    wxFAIL_MSG("Should be implemented if wxAUI_NB_MULTILINE is used");

    return 0;
}

void wxAuiTabArt::DrawTab(
                         wxDC& WXUNUSED(dc),
                         wxWindow* WXUNUSED(wnd),
                         const wxAuiNotebookPage& WXUNUSED(pane),
                         const wxRect& WXUNUSED(inRect),
                         int WXUNUSED(closeButtonState),
                         wxRect* WXUNUSED(outTabRect),
                         wxRect* WXUNUSED(outButtonRect),
                         int* WXUNUSED(xExtent))
{
    // This can only be called from the default implementation of
    // DrawPageTab(), which means that that function is not overridden
    // in the derived class -- but then this one must be.
    wxFAIL_MSG("Did you forget to override DrawPageTab()?");
}

int wxAuiTabArt::DrawPageTab(
                         wxDC& dc,
                         wxWindow* wnd,
                         wxAuiNotebookPage& page,
                         const wxRect& rect)
{
    wxRect* closeRect = nullptr;
    int closeState = wxAUI_BUTTON_STATE_HIDDEN;

    for ( auto& button : page.buttons )
    {
        if ( button.id == wxAUI_BUTTON_CLOSE )
        {
            closeRect = &button.rect;
            closeState = button.curState;
        }
        else
        {
            wxFAIL_MSG("Must be overridden if using buttons other than close");
        }
    }

    int xExtent = 0;

    DrawTab(dc, wnd, page, rect, closeState, &page.rect, closeRect, &xExtent);

    return xExtent;
}

wxSize wxAuiTabArt::GetTabSize(
                         wxReadOnlyDC& WXUNUSED(dc),
                         wxWindow* WXUNUSED(wnd),
                         const wxString& WXUNUSED(caption),
                         const wxBitmapBundle& WXUNUSED(bitmap),
                         bool WXUNUSED(active),
                         int WXUNUSED(closeButtonState),
                         int* WXUNUSED(xExtent))
{
    wxFAIL_MSG("Did you forget to override GetPageTabSize()?");

    return wxSize{};
}

wxSize wxAuiTabArt::GetPageTabSize(
                         wxReadOnlyDC& dc,
                         wxWindow* wnd,
                         const wxAuiNotebookPage& page,
                         int* xExtent)
{
    int closeState = wxAUI_BUTTON_STATE_HIDDEN;

    for ( const auto& button : page.buttons )
    {
        if ( button.id == wxAUI_BUTTON_CLOSE )
        {
            closeState = button.curState;
        }
        else
        {
            wxFAIL_MSG("Must be overridden if using buttons other than close");
        }
    }

    // This function allows passing null pointer for the extent, but
    // GetTabSize() doesn't, so give it something if necessary.
    int dummyExtent;

    return GetTabSize(dc, wnd, page.caption, page.bitmap, page.active,
                      closeState, xExtent ? xExtent : &dummyExtent);
}

// ----------------------------------------------------------------------------
// wxAuiTabArtBase
// ----------------------------------------------------------------------------

wxAuiTabArtBase::wxAuiTabArtBase()
    : m_normalFont(*wxNORMAL_FONT)
    , m_selectedFont(m_normalFont)
{
    m_selectedFont.SetWeight(wxFONTWEIGHT_BOLD);
    m_measuringFont = m_selectedFont;

    m_fixedTabWidth = wxWindow::FromDIP(100, nullptr);
}

void wxAuiTabArtBase::SetFlags(unsigned int flags)
{
    m_flags = flags;
}

void wxAuiTabArtBase::SetSizingInfo(const wxSize& tab_ctrl_size,
                                    size_t tab_count,
                                    wxWindow* wnd)
{
    if ( !wnd )
    {
        // This is only allowed for backwards compatibility, we should be
        // really passed a valid window.
        wnd = wxTheApp->GetTopWindow();
        wxCHECK_RET( wnd, "must have some window" );
    }

    m_fixedTabWidth = wnd->FromDIP(100);

    bool isVert = (m_flags & (wxAUI_NB_BOTTOM | wxAUI_NB_TOP)) != 0
               && (m_flags & (wxAUI_NB_LEFT | wxAUI_NB_RIGHT)) == 0;
    int tot_width;
    if (!isVert)
        tot_width = (int)tab_ctrl_size.y - GetIndentSize() - wnd->FromDIP(4);
    else
        tot_width = (int)tab_ctrl_size.x - GetIndentSize() - wnd->FromDIP(4);

    if (m_flags & wxAUI_NB_CLOSE_BUTTON)
        tot_width -= m_activeCloseBmp.GetPreferredLogicalSizeFor(wnd).x;
    if (m_flags & wxAUI_NB_WINDOWLIST_BUTTON)
        tot_width -= m_activeWindowListBmp.GetPreferredLogicalSizeFor(wnd).x;

    if (tab_count > 0)
    {
        m_fixedTabWidth = tot_width/(int)tab_count;
    }


    m_fixedTabWidth = wxMax(m_fixedTabWidth, wnd->FromDIP(100));

    if (m_fixedTabWidth > tot_width/2)
        m_fixedTabWidth = tot_width/2;

    m_fixedTabWidth = wxMin(m_fixedTabWidth, wnd->FromDIP(220));

    // We don't use this member variable ourselves any longer but keep it for
    // compatibility with the existing code, deriving from this class and using
    // it for its own purposes.
    if (!isVert)
        m_tabCtrlHeight = tab_ctrl_size.x;
    else
        m_tabCtrlHeight = tab_ctrl_size.y;
}

void wxAuiTabArtBase::SetNormalFont(const wxFont& font)
{
    m_normalFont = font;
}

void wxAuiTabArtBase::SetSelectedFont(const wxFont& font)
{
    m_selectedFont = font;
}

void wxAuiTabArtBase::SetMeasuringFont(const wxFont& font)
{
    m_measuringFont = font;
}

wxFont wxAuiTabArtBase::GetNormalFont() const
{
    return m_normalFont;
}

wxFont wxAuiTabArtBase::GetSelectedFont() const
{
    return m_selectedFont;
}

void wxAuiTabArtBase::InitBitmaps()
{
    m_activeCloseBmp = wxAuiCreateCloseButtonBitmap(GetButtonColour(wxAUI_BUTTON_CLOSE, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledCloseBmp = wxAuiCreateCloseButtonBitmap(GetButtonColour(wxAUI_BUTTON_CLOSE, wxAUI_BUTTON_STATE_DISABLED));

    m_activeLeftBmp = wxAuiCreateBitmap(left_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_LEFT, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledLeftBmp = wxAuiCreateBitmap(left_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_LEFT, wxAUI_BUTTON_STATE_DISABLED));
    m_activeRightBmp = wxAuiCreateBitmap(right_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_RIGHT, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledRightBmp = wxAuiCreateBitmap(right_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_RIGHT, wxAUI_BUTTON_STATE_DISABLED));
    m_activeWindowListBmp = wxAuiCreateBitmap(list_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_WINDOWLIST, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledWindowListBmp = wxAuiCreateBitmap(list_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_WINDOWLIST, wxAUI_BUTTON_STATE_DISABLED));

    // This is a bit confusing, but we use "pin" bitmap to indicate that the
    // tab is currently pinned, i.e. for the "unpin" button, and vice versa.
    m_activePinBmp = wxAuiCreateBitmap(unpin_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_PIN, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledPinBmp = wxAuiCreateBitmap(unpin_bitmap_data, 16, 16, GetButtonColour(wxAUI_BUTTON_PIN, wxAUI_BUTTON_STATE_DISABLED));

    m_activeUnpinBmp = wxAuiCreatePinButtonBitmap(GetButtonColour(wxAUI_BUTTON_PIN, wxAUI_BUTTON_STATE_NORMAL));
    m_disabledUnpinBmp = wxAuiCreatePinButtonBitmap(GetButtonColour(wxAUI_BUTTON_PIN, wxAUI_BUTTON_STATE_DISABLED));
}

const wxBitmapBundle*
wxAuiTabArtBase::GetButtonBitmapBundle(const wxAuiTabContainerButton& button) const
{
    if (button.curState & wxAUI_BUTTON_STATE_HIDDEN)
        return nullptr;

    const auto active = button.curState & (wxAUI_BUTTON_STATE_HOVER |
                                           wxAUI_BUTTON_STATE_PRESSED);

    switch (button.id)
    {
        case wxAUI_BUTTON_CLOSE:
            return active ? &m_activeCloseBmp : &m_disabledCloseBmp;

        case wxAUI_BUTTON_PIN:
            return button.curState & wxAUI_BUTTON_STATE_CHECKED
                    ? (active ? &m_activeUnpinBmp : &m_disabledUnpinBmp)
                    : (active ? &m_activePinBmp : &m_disabledPinBmp);
    }

    return nullptr;
}

bool
wxAuiTabArtBase::DoGetButtonRectAndBitmap(wxWindow* wnd,
                                          const wxRect& in_rect,
                                          int bitmap_id,
                                          int button_state,
                                          int orientation,
                                          wxRect* outRect,
                                          wxBitmap* outBitmap)
{
    wxBitmapBundle bb;
    wxRect rect;

    switch (bitmap_id)
    {
        case wxAUI_BUTTON_CLOSE:
            if (button_state & wxAUI_BUTTON_STATE_DISABLED)
                bb = m_disabledCloseBmp;
            else
                bb = m_activeCloseBmp;
            break;
        case wxAUI_BUTTON_LEFT:
            if (button_state & wxAUI_BUTTON_STATE_DISABLED)
                bb = m_disabledLeftBmp;
            else
                bb = m_activeLeftBmp;
            break;
        case wxAUI_BUTTON_RIGHT:
            if (button_state & wxAUI_BUTTON_STATE_DISABLED)
                bb = m_disabledRightBmp;
            else
                bb = m_activeRightBmp;
            break;
        case wxAUI_BUTTON_WINDOWLIST:
            if (button_state & wxAUI_BUTTON_STATE_DISABLED)
                bb = m_disabledWindowListBmp;
            else
                bb = m_activeWindowListBmp;
            break;
    }


    if (!bb.IsOk())
        return false;

    const wxBitmap bmp = bb.GetBitmapFor(wnd);

    rect = in_rect;

    bool isVert = (m_flags & (wxAUI_NB_BOTTOM | wxAUI_NB_TOP)) != 0
               && (m_flags & (wxAUI_NB_LEFT | wxAUI_NB_RIGHT)) == 0;

    if (orientation == wxLEFT)
    {
        rect.SetX(((in_rect.x + in_rect.width)/2) - (bmp.GetLogicalHeight()/2));
        rect.SetSize(bmp.GetLogicalSize());
        rect.SetY(in_rect.y+1);
    }
    else
    {
        rect.SetSize(bmp.GetLogicalSize());
        if (!isVert)
            rect.SetY(in_rect.y + in_rect.height - rect.GetHeight());
        else
            rect.SetY(((in_rect.y + in_rect.height)/2) - (rect.GetHeight()/2));
        rect.SetX(in_rect.x + in_rect.width - rect.GetWidth());
    }

    IndentPressedBitmap(wnd, &rect, button_state);

    if ( outRect )
        *outRect = rect;
    if ( outBitmap )
        *outBitmap = bmp;

    return true;
}

int
wxAuiTabArtBase::GetButtonRect(wxReadOnlyDC& WXUNUSED(dc),
                               wxWindow* wnd,
                               const wxRect& inRect,
                               int bitmapId,
                               int buttonState,
                               int orientation,
                               wxRect* outRect)
{
    wxRect rect;
    DoGetButtonRectAndBitmap(wnd, inRect,
                             bitmapId, buttonState, orientation,
                             &rect);
    if ( outRect )
        *outRect = rect;

    return rect.width;
}

void
wxAuiTabArtBase::DrawButtonBitmap(wxDC& dc,
                                  const wxRect& rect,
                                  const wxBitmap& bmp,
                                  int WXUNUSED(buttonState))
{
    dc.DrawBitmap(bmp, rect.x, rect.y, true);
}

void
wxAuiTabArtBase::DrawButton(wxDC& dc,
                            wxWindow* wnd,
                            const wxRect& in_rect,
                            int bitmap_id,
                            int button_state,
                            int orientation,
                            wxRect* out_rect)
{
    wxRect rect;
    wxBitmap bmp;

    if ( !DoGetButtonRectAndBitmap(wnd, in_rect,
                                   bitmap_id, button_state, orientation,
                                   &rect, &bmp) )
        return;

    DrawButtonBitmap(dc, rect, bmp, button_state);

    *out_rect = rect;
}

int
wxAuiTabArtBase::ShowDropDown(wxWindow* wnd,
                              const wxAuiNotebookPageArray& pages,
                              int /*active_idx*/)
{
    wxMenu menuPopup;

    constexpr int MENU_ID_BASE = 1000;
    int id = MENU_ID_BASE;

    for ( const auto& page : pages )
    {
        // Preserve ampersands possibly present in the caption string by
        // escaping them before passing the caption to wxMenuItem.
        wxString caption = wxControl::EscapeMnemonics(page.caption);

        // if there is no caption, make it a space.  This will prevent
        // an assert in the menu code.
        if (caption.IsEmpty())
            caption = wxT(" ");

        wxMenuItem* item = new wxMenuItem(nullptr, id++, caption);
        if (page.bitmap.IsOk())
            item->SetBitmap(page.bitmap.GetBitmapFor(wnd));
        menuPopup.Append(item);
    }

    // find out where to put the popup menu of window items
    wxPoint pt = ::wxGetMousePosition();
    pt = wnd->ScreenToClient(pt);

    // find out the screen coordinate at the bottom of the tab ctrl
    wxRect cli_rect = wnd->GetClientRect();
    if (m_flags & (wxAUI_NB_LEFT | wxAUI_NB_RIGHT))
        pt.x = cli_rect.x + cli_rect.width;
    else
        pt.y = cli_rect.y + cli_rect.height;

    const int command = wnd->GetPopupMenuSelectionFromUser(menuPopup, pt);

    if (command >= MENU_ID_BASE)
        return command - MENU_ID_BASE;

    return wxNOT_FOUND;
}

int wxAuiTabArtBase::GetBorderWidth(wxWindow* wnd)
{
    wxAuiManager* mgr = wxAuiManager::GetManager(wnd);
    if (mgr)
    {
        wxAuiDockArt* art = mgr->GetArtProvider();
        if (art)
            return art->GetMetricForWindow(wxAUI_DOCKART_PANE_BORDER_SIZE, wnd);
    }
    return 1;
}

int wxAuiTabArtBase::GetAdditionalBorderSpace(wxWindow* WXUNUSED(wnd))
{
    return 0;
}

void wxAuiTabArtBase::DrawBorder(wxDC& dc, wxWindow* wnd, const wxRect& rect)
{
    int i, border_width = GetBorderWidth(wnd);

    wxRect theRect(rect);
    for (i = 0; i < border_width; ++i)
    {
        dc.DrawRectangle(theRect.x, theRect.y, theRect.width, theRect.height);
        theRect.Deflate(1);
    }
}

// ----------------------------------------------------------------------------
// wxAuiFlatTabArt
// ----------------------------------------------------------------------------

// This private struct contains colours etc used by wxAuiFlatTabArt. Having it
// reduces physical coupling and will allow us to modify its implementation
// without breaking the ABI.
struct wxAuiFlatTabArt::Data
{
    Data() = default;
    Data(const Data&) = default;

    // It could be made default-assignable too, but there should be no need to
    // ever assign objects of this class, so don't define the assignment
    // operator.
    Data& operator=(const Data&) = delete;

    void InitColours()
    {
        m_fgActive = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
        m_bgActive = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);

        m_fgNormal = m_fgActive;
        m_bgNormal = wxAuiDimColour(m_bgActive, 10);
        m_bgWindow = wxAuiDimColour(m_bgActive, 5);

        m_fgHilite = wxSystemSettings::GetColour(wxSYS_COLOUR_HOTLIGHT);
        m_fgDimmed = wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);
    }

    // Colours used for drawing.
    wxColour m_fgActive;    // Text of the current tab.
    wxColour m_bgActive;    // Background of the current tab.
    wxColour m_fgNormal;    // Text of the non-current tabs.
    wxColour m_bgNormal;    // Background of normal tabs.
    wxColour m_bgWindow;    // Background showing through between the tabs.
    wxColour m_fgHilite;    // Used for highlighting the current tab.
    wxColour m_fgDimmed;    // Text or buttons on the non-current tabs.

    // Extra space in DIPs.
    static const int MARGIN = 3;
    static const int PADDING_X = 8;
    static const int PADDING_Y = 5;
};

wxAuiFlatTabArt::wxAuiFlatTabArt()
    : wxAuiTabArtBase(),
      m_data(new Data())
{
    UpdateColoursFromSystem();
}

wxAuiFlatTabArt::wxAuiFlatTabArt(wxAuiFlatTabArt* other)
    : wxAuiTabArtBase(*other),
      m_data(new Data(*other->m_data))
{
}

wxAuiFlatTabArt::~wxAuiFlatTabArt()
{
    delete m_data;
}

void wxAuiFlatTabArt::UpdateColoursFromSystem()
{
    m_data->InitColours();

    InitBitmaps();
}

void wxAuiFlatTabArt::SetColour(const wxColour& colour)
{
    m_data->m_fgNormal = colour;
}

void wxAuiFlatTabArt::SetActiveColour(const wxColour& colour)
{
    m_data->m_fgActive = colour;

    InitBitmaps();
}

wxColour
wxAuiFlatTabArt::GetButtonColour(wxAuiButtonId WXUNUSED(button),
                                 wxAuiPaneButtonState state) const
{
    switch ( state )
    {
        case wxAUI_BUTTON_STATE_NORMAL:
            return m_data->m_fgActive;

        case wxAUI_BUTTON_STATE_DISABLED:
            return m_data->m_fgDimmed;

        default:
            wxFAIL_MSG("unsupported button state");
    }

    return {};
}

wxAuiTabArt* wxAuiFlatTabArt::Clone()
{
    return new wxAuiFlatTabArt(this);
}

void
wxAuiFlatTabArt::DrawBackground(wxDC& dc,
                                wxWindow* WXUNUSED(wnd),
                                const wxRect& rect)
{
    dc.SetBrush(m_data->m_bgWindow);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(rect);
}

int
wxAuiFlatTabArt::DrawPageTab(wxDC& dc,
                             wxWindow* wnd,
                             wxAuiNotebookPage& page,
                             const wxRect& rect)
{
    // For LEFT/RIGHT: draw as a horizontal TOP tab into a bitmap, then rotate
    if (m_flags & wxAUI_NB_LEFT || m_flags & wxAUI_NB_RIGHT)
    {
        const bool isLeft = (m_flags & wxAUI_NB_LEFT) != 0;

        // Compute the tab size for a horizontal layout
        int xExtent = 0;
        const wxSize size = GetPageTabSize(dc, wnd, page, &xExtent);

        // The horizontal tab dimensions: width = long dim, height = strip width
        const int hTabWidth = size.x;   // long dimension (text+buttons)
        const int hTabHeight = size.y;  // strip width (narrow)

        // Draw into a horizontal bitmap
        wxBitmap bmp(hTabWidth, hTabHeight, 32);
        wxMemoryDC memDC(bmp);
        memDC.SetBackground(*wxTRANSPARENT_BRUSH);
        memDC.Clear();

        // Draw into memDC as a horizontal tab
        wxRect hRect(0, 0, hTabWidth, hTabHeight);

        // Draw background
        const wxColour bg = page.active ? m_data->m_bgActive : m_data->m_bgNormal;
        memDC.SetBrush(bg);
        memDC.SetPen(*wxTRANSPARENT_PEN);
        memDC.DrawRectangle(hRect);

        // Draw outline left/top
        memDC.SetPen(m_data->m_bgWindow);
        memDC.DrawLine(hRect.GetLeft(), hRect.GetTop(),
                       hRect.GetLeft(), hRect.GetBottom());
        memDC.DrawLine(hRect.GetLeft(), hRect.GetTop(),
                       hRect.GetRight(), hRect.GetTop());

        if (page.active)
        {
            memDC.SetBrush(m_data->m_fgHilite);
            memDC.SetPen(*wxTRANSPARENT_PEN);
            const int THICKNESS = wnd->FromDIP(2);
            const int y = m_flags & wxAUI_NB_BOTTOM
                            ? hRect.GetBottom() - THICKNESS
                            : hRect.GetTop();
            memDC.DrawRectangle(hRect.GetLeft() + 1, y,
                                hRect.GetWidth() - 1, THICKNESS);
        }

        // Draw bitmap icon
        int xStart = wnd->FromDIP(Data::PADDING_X);
        if (page.bitmap.IsOk())
        {
            const wxBitmap bmpIcon = page.bitmap.GetBitmapFor(wnd);
            const wxSize bitmapSize = bmpIcon.GetLogicalSize();
            memDC.DrawBitmap(bmpIcon, xStart,
                             (hTabHeight - bitmapSize.y - 1) / 2, true);
            xStart += bitmapSize.x + wnd->FromDIP(Data::MARGIN);
        }

        // Draw buttons
        int buttonsWidth = 0;
        for (const auto& button : page.buttons)
        {
            const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
            if (!bb)
                continue;
            buttonsWidth += bb->GetBitmapFor(wnd).GetLogicalWidth();
        }

        int xEnd = hTabWidth - wnd->FromDIP(Data::PADDING_X);
        if (buttonsWidth)
        {
            xEnd -= buttonsWidth;
            int buttonX = xEnd;
            for (auto& button : page.buttons)
            {
                const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
                if (!bb)
                    continue;
                const wxBitmap bmpBtn = bb->GetBitmapFor(wnd);
                const wxSize buttonSize = bmpBtn.GetLogicalSize();
                button.rect.x = buttonX;
                button.rect.y = (hTabHeight - buttonSize.y - 1) / 2;
                button.rect.width = buttonSize.x;
                button.rect.height = buttonSize.y;
                IndentPressedBitmap(wnd, &button.rect, button.curState);
                memDC.DrawBitmap(bmpBtn, button.rect.GetPosition(), true);
                buttonX += buttonSize.x;
            }
            xEnd -= wnd->FromDIP(Data::MARGIN);
        }

        // Draw text
        memDC.SetFont(page.active ? m_selectedFont : m_normalFont);
        memDC.SetTextForeground(page.active ? m_data->m_fgActive : m_data->m_fgNormal);
        const wxString& text = wxControl::Ellipsize(page.caption, memDC,
                                                    wxELLIPSIZE_END,
                                                    xEnd - xStart);
        const int textHeight = memDC.GetTextExtent(text).y;
        memDC.DrawText(text, xStart, (hTabHeight - textHeight - 1) / 2);

        memDC.SelectObject(wxNullBitmap);

        // Rotate
        wxImage img = bmp.ConvertToImage();
        if (isLeft)
            img = img.Rotate90(false);  // CCW for LEFT
        else
            img = img.Rotate90(true);   // CW for RIGHT

        // Draw rotated bitmap at the correct screen position
        dc.DrawBitmap(wxBitmap(img), rect.x, rect.y, true);
        page.rect = wxRect(rect.x, rect.y, img.GetWidth(), img.GetHeight());

        return xExtent;
    }

    // Clip everything we do here to the provided rectangle.
    wxDCClipper clip(dc, rect);

    // Compute the size of the tab.
    int xExtent = 0;
    const wxSize size = GetPageTabSize(dc, wnd, page, &xExtent);

    page.rect = wxRect(rect.GetPosition(), size);

    // Draw the tab background and highlight it if it's active.
    const wxColour bg = page.active ? m_data->m_bgActive : m_data->m_bgNormal;
    dc.SetBrush(bg);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(page.rect);

    // Draw the outline only on the left/top sides to avoid double borders.
    dc.SetPen(m_data->m_bgWindow);
    dc.DrawLine(page.rect.GetLeft(), page.rect.GetTop(),
                page.rect.GetLeft(), page.rect.GetBottom());
    dc.DrawLine(page.rect.GetLeft(), page.rect.GetTop(),
                page.rect.GetRight(), page.rect.GetTop());

    if ( page.active )
    {
        dc.SetBrush(m_data->m_fgHilite);
        dc.SetPen(*wxTRANSPARENT_PEN);

        // 1px border is too thin to be noticeable, so make it thicker.
        const int THICKNESS = wnd->FromDIP(2);

        const int y = m_flags & wxAUI_NB_BOTTOM
                        ? page.rect.GetBottom() - THICKNESS
                        : page.rect.GetTop();

        dc.DrawRectangle(page.rect.GetLeft() + 1, y,
                         page.rect.GetWidth() - 1, THICKNESS);
    }

    // Draw the icon, if any.
    int xStart = rect.x + wnd->FromDIP(Data::PADDING_X);
    if ( page.bitmap.IsOk() )
    {
        const wxBitmap bmp = page.bitmap.GetBitmapFor(wnd);
        const wxSize bitmapSize = bmp.GetLogicalSize();

        dc.DrawBitmap(bmp,
                      xStart,
                      rect.y + (size.y - bitmapSize.y - 1)/2,
                      true /* use mask */);

        xStart += bitmapSize.x + wnd->FromDIP(Data::MARGIN);
    }

    // Draw buttons: start by computing their total width (note that we don't
    // use any margin between them currently because the bitmaps we use don't
    // need it as they have sufficient padding already).
    int buttonsWidth = 0;
    for ( const auto& button : page.buttons )
    {
        const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
        if ( !bb )
            continue;

        buttonsWidth += bb->GetBitmapFor(wnd).GetLogicalWidth();
    }

    // Now draw them and update their rectangles.
    int xEnd = rect.x + size.x - wnd->FromDIP(Data::PADDING_X);
    if ( buttonsWidth )
    {
        xEnd -= buttonsWidth;

        int buttonX = xEnd;
        for ( auto& button : page.buttons )
        {
            const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
            if ( !bb )
                continue;

            const wxBitmap bmp = bb->GetBitmapFor(wnd);

            const wxSize buttonSize = bmp.GetLogicalSize();

            button.rect.x = buttonX;
            button.rect.y = rect.y + (size.y - buttonSize.y - 1)/2;
            button.rect.width = buttonSize.x;
            button.rect.height = buttonSize.y;

            IndentPressedBitmap(wnd, &button.rect, button.curState);
            dc.DrawBitmap(bmp, button.rect.GetPosition(), true);

            buttonX += buttonSize.x;
        }

        xEnd -= wnd->FromDIP(Data::MARGIN);
    }

    // Finally draw tab text.
    dc.SetFont(page.active ? m_selectedFont : m_normalFont);
    dc.SetTextForeground(page.active ? m_data->m_fgActive : m_data->m_fgNormal);

    const wxString& text = wxControl::Ellipsize(page.caption,
                                                dc,
                                                wxELLIPSIZE_END,
                                                xEnd - xStart);

    const int textHeight = dc.GetTextExtent(text).y;
    dc.DrawText(text, xStart, rect.y + (size.y - textHeight - 1)/2);

    return xExtent;
}

wxSize
wxAuiFlatTabArt::GetPageTabSize(wxReadOnlyDC& dc,
                                wxWindow* wnd,
                                const wxAuiNotebookPage& page,
                                int* xExtent)
{
    dc.SetFont(m_measuringFont);

    // Start with the text size.
    wxSize size = dc.GetTextExtent(page.caption);

    // Add space for the buttons, if any.
    bool firstButton = true;
    for ( const auto& button : page.buttons )
    {
        const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
        if ( !bb )
            continue;

        if ( firstButton )
        {
            size.x += wnd->FromDIP(Data::MARGIN);
            firstButton = false;
        }

        size.x += bb->GetBitmapFor(wnd).GetLogicalWidth();
    }

    // Add space for the optional bitmap too.
    if ( page.bitmap.IsOk() )
    {
        const wxSize bitmapSize = page.bitmap.GetPreferredLogicalSizeFor(wnd);

        size.x += bitmapSize.x + wnd->FromDIP(Data::MARGIN);

        // Increase the height if necessary (the width is never affected here).
        size.IncTo(bitmapSize);
    }

    // Add padding around the contents.
    size += wnd->FromDIP(2*wxSize(Data::PADDING_X, Data::PADDING_Y));

    // After going to all the trouble of computing the fitting size, replace it
    // with fixed width if this is what we're supposed to use (but skipping
    // width computation in this case would make the code more complicated for
    // no real gain).
    if ( m_flags & wxAUI_NB_TAB_FIXED_WIDTH )
    {
        size.x = m_fixedTabWidth;
    }

    if ( xExtent )
        *xExtent = size.x;

    return size;
}

int
wxAuiFlatTabArt::GetBestTabCtrlSize(wxWindow* wnd,
                                    const wxAuiNotebookPageArray& pages,
                                    const wxSize& requiredBmpSize)
{
    wxInfoDC dc(wnd);
    dc.SetFont(m_measuringFont);

    // Enforce the bitmap size if specified.
    wxBitmapBundle measureBmp;
    if ( requiredBmpSize.IsFullySpecified() )
        measureBmp = wxBitmap(requiredBmpSize);

    wxSize size;

    // Note that we intentionally make a copy of the page as we modify it below.
    for ( auto page : pages )
    {
        if ( measureBmp.IsOk() )
            page.bitmap = measureBmp;

        page.active = true;

        size.IncTo(GetPageTabSize(dc, wnd, page));
    }

    return size.y;
}

int wxAuiFlatTabArt::GetIndentSize()
{
    return 0;
}

// -- wxAuiGenericTabArt class implementation --

wxAuiGenericTabArt::wxAuiGenericTabArt()
    : wxAuiTabArtBase()
{
    UpdateColoursFromSystem();
}

void wxAuiGenericTabArt::UpdateColoursFromSystem()
{
    InitColours();

    InitBitmaps();
}

void wxAuiGenericTabArt::InitColours()
{
    wxColor baseColour = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);

    // the baseColour is too pale to use as our base colour,
    // so darken it a bit --
    if ((255-baseColour.Red()) +
        (255-baseColour.Green()) +
        (255-baseColour.Blue()) < 60)
    {
        baseColour = baseColour.ChangeLightness(92);
    }

    m_activeColour = baseColour;
    m_baseColour = baseColour;
    wxColor borderColour = baseColour.ChangeLightness(75);

    m_borderPen = wxPen(borderColour);
    m_baseColourPen = wxPen(m_baseColour);
    m_baseColourBrush = wxBrush(m_baseColour);
}

wxColour
wxAuiGenericTabArt::GetButtonColour(wxAuiButtonId button,
                                    wxAuiPaneButtonState state) const
{
    switch ( state )
    {
        case wxAUI_BUTTON_STATE_NORMAL:
            return wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

        case wxAUI_BUTTON_STATE_DISABLED:
            // We use a different colour for the "Close" button which is the
            // most important one.
            if ( button == wxAUI_BUTTON_CLOSE )
            {
                return wxAuiDimColour(wxSystemSettings::GetColour(wxSYS_COLOUR_INACTIVECAPTIONTEXT));
            }

            return wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);

        default:
            wxFAIL_MSG("unsupported button state");
    }

    return {};
}

wxAuiTabArt* wxAuiGenericTabArt::Clone()
{
    return new wxAuiGenericTabArt(*this);
}

void wxAuiGenericTabArt::DrawBackground(wxDC& dc,
                                        wxWindow* WXUNUSED(wnd),
                                        const wxRect& rect)
{
    // draw background using arbitrary hard-coded, but at least adapted to dark
    // mode, gradient
    int topLightness, bottomLightness;
    if (wxSystemSettings::GetAppearance().IsUsingDarkBackground())
    {
        topLightness = 110;
        bottomLightness = 90;
    }
    else
    {
        topLightness = 90;
        bottomLightness = 170;
    }

    wxColor top_color    = m_baseColour.ChangeLightness(topLightness);
    wxColor bottom_color = m_baseColour.ChangeLightness(bottomLightness);
    wxRect r;
    wxDirection d = wxSOUTH;

   if (m_flags & wxAUI_NB_BOTTOM)
   {
       r = wxRect(rect.x, rect.y, rect.width+2, rect.height);
       d = wxSOUTH;
   }
   else if (m_flags & wxAUI_NB_LEFT)
   {
       r = wxRect(rect.x, rect.y, rect.width-3, rect.height+2);
       d = wxEAST;
   }
   else if (m_flags & wxAUI_NB_RIGHT)
   {
       r = wxRect(rect.x, rect.y, rect.width, rect.height+2);
       d = wxEAST;
   }
   else //for wxAUI_NB_TOP
   {
       r = wxRect(rect.x, rect.y, rect.width+2, rect.height-3);
       d = wxSOUTH;
   }

    dc.GradientFillLinear(r, top_color, bottom_color, d);


   // draw base lines

   dc.SetPen(m_borderPen);
   int y = rect.GetHeight();
   int w = rect.GetWidth();

   if (m_flags & wxAUI_NB_BOTTOM)
   {
       dc.SetBrush(wxBrush(bottom_color));
       dc.DrawRectangle(-1, 0, w+2, 4);
   }
   else if (m_flags & wxAUI_NB_LEFT)
   {
       dc.SetBrush(m_baseColourBrush);
       dc.DrawRectangle(w-4, -1, 4, y+2);
   }
   else if (m_flags & wxAUI_NB_RIGHT)
   {
       dc.SetBrush(wxBrush(bottom_color));
       dc.DrawRectangle(0, -1, 4, y+2);
   }
   else //for wxAUI_NB_TOP
   {
       dc.SetBrush(m_baseColourBrush);
       dc.DrawRectangle(-1, y-4, w+2, 4);
   }
}


// DrawPageTab() draws the tab for the given page.
//
// It updates the page rectangle and returns the amount to advance by to the
// start of the next tab.

int wxAuiGenericTabArt::DrawPageTab(
                                 wxDC& dc,
                                 wxWindow* wnd,
                                 wxAuiNotebookPage& page,
                                 const wxRect& in_rect)
{
    wxCoord normal_textx, normal_texty;
    wxCoord selected_textx, selected_texty;
    wxCoord textx, texty;

    // if the caption is empty, measure some temporary text
    wxString caption = page.caption;
    if (caption.empty())
        caption = wxT("Xj");

    dc.SetFont(m_selectedFont);
    dc.GetTextExtent(caption, &selected_textx, &selected_texty);

    dc.SetFont(m_normalFont);
    dc.GetTextExtent(caption, &normal_textx, &normal_texty);

    // Check if we need whole-tab rotation
    bool useRotation = false;
    bool isLeft = false;
    int savedFlags = m_flags;
    if ((m_flags & wxAUI_NB_LEFT) || (m_flags & wxAUI_NB_RIGHT))
    {
        isLeft = (m_flags & wxAUI_NB_LEFT) != 0;
        useRotation = true;
    }

    // figure out the size of the tab
    int xExtent = 0;
    wxSize tab_size = GetPageTabSize(dc, wnd, page, &xExtent);

    wxCoord tab_height, tab_width, tab_x, tab_y;
    if (useRotation)
    {
        // For LEFT/RIGHT: draw into a memory DC as a TOP tab, then rotate
        tab_height = tab_size.y;  // long dimension
        tab_width = m_tabCtrlHeight - 3;  // strip width
        tab_x = in_rect.x + (isLeft ? in_rect.width - tab_width : 0);
        tab_y = in_rect.y;

        wxCoord screen_tab_x = tab_x;
        wxCoord screen_tab_y = tab_y;
        wxCoord screen_tab_width = tab_width;
        wxCoord screen_tab_height = tab_height;

        // Virtual TOP in_rect: width = long dim, height = strip width
        wxRect virtual_in_rect(0, 0, tab_height, tab_width);

        // Create bitmap
        wxBitmap bmp(tab_height, tab_width, 32);
        wxMemoryDC memDC(bmp);
        memDC.SetBackground(*wxTRANSPARENT_BRUSH);
        memDC.Clear();

        // Force TOP — recursive call won't re-enter rotation block
        m_flags = wxAUI_NB_TOP;

        DrawPageTab(memDC, wnd, page, virtual_in_rect);

        memDC.SelectObject(wxNullBitmap);
        m_flags = savedFlags;

        // Rotate and blit
        wxImage img = bmp.ConvertToImage();
        if (isLeft)
            img = img.Rotate90(false);
        else
            img = img.Rotate90(true);

        dc.DrawBitmap(wxBitmap(img), screen_tab_x, screen_tab_y, true);

        page.rect = wxRect(screen_tab_x, screen_tab_y,
                           screen_tab_width, screen_tab_height);

        return xExtent;
    }
    else if (!IsVertical())
    {
        wxSwap(selected_textx, selected_texty);
        wxSwap(normal_textx, normal_texty);

        tab_height = tab_size.y;
        tab_width = m_tabCtrlHeight - 3;
        tab_x = in_rect.x + in_rect.width - tab_width;
        tab_y = in_rect.y;
    }
    else //if (IsVertical())
    {
        tab_height = m_tabCtrlHeight - 3;
        tab_width = tab_size.x;
        tab_x = in_rect.x;
        tab_y = in_rect.y + in_rect.height - tab_height;
    }


    caption = page.caption;


    // select pen, brush and font for the tab to be drawn

    if (page.active)
    {
        dc.SetFont(m_selectedFont);
        textx = selected_textx;
        texty = selected_texty;
    }
    else
    {
        dc.SetFont(m_normalFont);
        textx = normal_textx;
        texty = normal_texty;
    }


    // create points that will make the tab outline

    int text_angle = 0;
    int drawn_tab_height;
    wxPoint border_points[6];
    wxDCClipper clip(dc, in_rect);
    if (m_flags & wxAUI_NB_BOTTOM)
    {
        border_points[0] = wxPoint(tab_x,             tab_y);
        border_points[1] = wxPoint(tab_x,             tab_y+tab_height-6);
        border_points[2] = wxPoint(tab_x+2,           tab_y+tab_height-4);
        border_points[3] = wxPoint(tab_x+tab_width-2, tab_y+tab_height-4);
        border_points[4] = wxPoint(tab_x+tab_width,   tab_y+tab_height-6);
        border_points[5] = wxPoint(tab_x+tab_width,   tab_y);

        drawn_tab_height = border_points[0].y - border_points[1].y;
    }
    else if (m_flags & wxAUI_NB_LEFT)
    {
        text_angle = 90;

        border_points[0] = wxPoint(tab_x+tab_width-4,tab_y+tab_height);
        border_points[1] = wxPoint(tab_x+2,          tab_y+tab_height);
        border_points[2] = wxPoint(tab_x,            tab_y+tab_height-2);
        border_points[3] = wxPoint(tab_x,            tab_y+2);
        border_points[4] = wxPoint(tab_x+2,          tab_y);
        border_points[5] = wxPoint(tab_x+tab_width-4,tab_y);

        drawn_tab_height = border_points[0].x - border_points[1].x;
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        text_angle = 270;

        border_points[0] = wxPoint(tab_x,            tab_y);
        border_points[1] = wxPoint(tab_x+tab_width-6,tab_y);
        border_points[2] = wxPoint(tab_x+tab_width-4,tab_y+2);
        border_points[3] = wxPoint(tab_x+tab_width-4,tab_y+tab_height-2);
        border_points[4] = wxPoint(tab_x+tab_width-6,tab_y+tab_height);
        border_points[5] = wxPoint(tab_x,            tab_y+tab_height);

        drawn_tab_height = border_points[1].x - border_points[0].x;
    }
    else //if (m_flags & wxAUI_NB_TOP)
    {
        border_points[0] = wxPoint(tab_x,             tab_y+tab_height-4);
        border_points[1] = wxPoint(tab_x,             tab_y+2);
        border_points[2] = wxPoint(tab_x+2,           tab_y);
        border_points[3] = wxPoint(tab_x+tab_width-2, tab_y);
        border_points[4] = wxPoint(tab_x+tab_width,   tab_y+2);
        border_points[5] = wxPoint(tab_x+tab_width,   tab_y+tab_height-4);

        drawn_tab_height = border_points[0].y - border_points[1].y;
    }

    int drawn_tab_yoff = border_points[1].y;
    int drawn_tab_xoff = border_points[1].x;

    bool isdark = wxSystemSettings::GetAppearance().IsUsingDarkBackground();

    wxColor back_color = m_baseColour;
    if (page.active)
    {
        // draw active tab

        // draw base background color
        wxRect r(tab_x, tab_y, tab_width, tab_height);
        dc.SetPen(wxPen(m_activeColour));
        dc.SetBrush(wxBrush(m_activeColour));
        if (!IsVertical())
            dc.DrawRectangle(r.x+1, r.y+1, r.width-4, r.height-1);
        else
            dc.DrawRectangle(r.x+1, r.y+1, r.width-1, r.height-4);

        // this white helps fill out the gradient at the top of the tab
        wxColor gradient = *wxWHITE;
        if (isdark)
        {
            //dark mode, we go darker
            gradient = m_activeColour.ChangeLightness(70);
        }
        back_color = gradient;

        dc.SetPen(wxPen(gradient));
        dc.SetBrush(wxBrush(gradient));
        if (!IsVertical())
            dc.DrawRectangle(r.x+1, r.y+2, r.width-4, r.height-3);
        else
            dc.DrawRectangle(r.x+2, r.y+1, r.width-3, r.height-4);

        // these two points help the rounded corners appear more antialiased
        dc.SetPen(wxPen(m_activeColour));
        if (m_flags & wxAUI_NB_LEFT)
        {
            dc.DrawPoint(r.x+1, r.y+2);
            dc.DrawPoint(r.x+1, r.y+r.height-2);
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            dc.DrawPoint(r.x+r.width-1, r.y+2);
            dc.DrawPoint(r.x+r.width+1, r.y+r.height-2);
        }
        else
        {
            dc.DrawPoint(r.x+2, r.y+1);
            dc.DrawPoint(r.x+r.width-2, r.y+1);
        }

        // set rectangle down a bit for gradient drawing
        if (!IsVertical())
        {
            r.SetWidth(r.GetWidth()/2);
            r.y += 2;
            r.height -= 3;
            r.x += r.width;
            r.x -= 1;
        }
        else
        {
            r.SetHeight(r.GetHeight()/2);
            r.x += 2;
            r.width -= 3;
            r.y += r.height;
            r.y -= 2;
        }

        // draw gradient background
        wxColor top_color = gradient;
        wxColor bottom_color = m_activeColour;
        if (!IsVertical())
            dc.GradientFillLinear(r, bottom_color, top_color, wxWEST);
        else
            dc.GradientFillLinear(r, bottom_color, top_color, wxNORTH);
    }
    else
    {
        // draw inactive tab

        wxRect r;
        if (!IsVertical())
            r = wxRect(tab_x+1, tab_y, tab_width-3, tab_height);
        else
            r = wxRect(tab_x, tab_y+1, tab_width, tab_height-3);

        // start the gradient up a bit and leave the inside border inset
        // by a pixel for a 3D look.  Only the top half of the inactive
        // tab will have a slight gradient
        if (!IsVertical())
        {
            r.y += 3;
            r.x++;
            r.height -= 4;
            r.width /= 2;
            r.width--;
        }
        else
        {
            r.x += 3;
            r.y++;
            r.width -= 4;
            r.height /= 2;
            r.height--;
        }

        // -- draw top gradient fill for glossy look
        wxColor top_color = m_baseColour;
        wxColor bottom_color = top_color.ChangeLightness(160);
        if (isdark)
        {
            //dark mode, we go darker
            top_color = m_activeColour.ChangeLightness(70);
            bottom_color = m_baseColour;
        }

        if (!IsVertical())
        {
            dc.GradientFillLinear(r, top_color, bottom_color, wxEAST);

            r.x += r.width;
            r.x--;
        }
        else
        {
            dc.GradientFillLinear(r, bottom_color, top_color, wxNORTH);

            r.y += r.height;
            r.y--;
        }

        // -- draw bottom fill for glossy look
        top_color = m_baseColour;
        bottom_color = m_baseColour;
        if (!IsVertical())
            dc.GradientFillLinear(r, top_color, bottom_color, wxWEST);
        else
            dc.GradientFillLinear(r, top_color, bottom_color, wxSOUTH);
    }

    // draw tab outline
    dc.SetPen(m_borderPen);
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.DrawPolygon(WXSIZEOF(border_points), border_points);

    // there are two horizontal grey lines at the bottom of the tab control,
    // this gets rid of the top one of those lines in the tab control
    if (page.active)
    {
        if (m_flags & wxAUI_NB_BOTTOM || m_flags & wxAUI_NB_RIGHT)
            dc.SetPen(wxPen(m_baseColour.ChangeLightness(170)));
        else //for wxAUI_NB_TOP & wxAUI_NB_LEFT
            dc.SetPen(m_baseColourPen);

        if (!IsVertical())
        {
            dc.DrawLine(border_points[0].x,
                        border_points[0].y+1,
                        border_points[5].x,
                        border_points[5].y);
        }
        else
        {
            dc.DrawLine(border_points[0].x+1,
                        border_points[0].y,
                        border_points[5].x,
                        border_points[5].y);
        }
    }


    int text_offset;
    int bitmap_offset = 0;
    if (page.bitmap.IsOk())
    {
        const wxBitmap bitmap = page.bitmap.GetBitmapFor(wnd);

        if (m_flags & wxAUI_NB_LEFT)
        {
            bitmap_offset = tab_y + tab_height - bitmap.GetLogicalWidth() - wnd->FromDIP(7);

            // draw bitmap
            dc.DrawBitmap(bitmap.ConvertToImage().Rotate90(false),
                          drawn_tab_xoff + (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2),
                          bitmap_offset,
                          true);

            text_offset = bitmap_offset;
            text_offset -= wnd->FromDIP(3); // bitmap padding
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            bitmap_offset = tab_y + wnd->FromDIP(8);

            // draw bitmap
            dc.DrawBitmap(bitmap.ConvertToImage().Rotate90(true),
                          drawn_tab_xoff - (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2) + 1,
                          bitmap_offset,
                          true);

            text_offset = bitmap_offset + bitmap.GetLogicalWidth();
            text_offset += wnd->FromDIP(3);
        }
        else //if (IsVertical())
        {
            bitmap_offset = tab_x + wnd->FromDIP(8);
            int margin = (m_flags & wxAUI_NB_BOTTOM ? 1 : 0);

            // draw bitmap
            dc.DrawBitmap(bitmap,
                          bitmap_offset,
                          drawn_tab_yoff + (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2) + margin,
                          true);

            text_offset = bitmap_offset + bitmap.GetLogicalWidth();
            text_offset += wnd->FromDIP(3); // bitmap padding
        }
    }
    else
    {
        if (m_flags & wxAUI_NB_LEFT)
            text_offset = tab_y + tab_height - wnd->FromDIP(8);
        else if (m_flags & wxAUI_NB_RIGHT)
            text_offset = tab_y + wnd->FromDIP(8);
        else
            text_offset = tab_x + wnd->FromDIP(8);
    }

    // draw buttons: start by computing their total width (note that we don't
    // use any padding between them currently because the current bitmaps don't
    // need it)
    int buttonsWidth = 0;
    for (auto& button : page.buttons)
    {
        const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
        if (!bb)
            continue;

        const wxBitmap bmp = bb->GetBitmapFor(wnd);
        buttonsWidth += bmp.GetLogicalWidth();
    }

    // now draw them
    int buttonX = tab_x + tab_width - buttonsWidth - wnd->FromDIP(1);
    bool rotated = (m_flags & (wxAUI_NB_LEFT | wxAUI_NB_RIGHT)) != 0;
    bool isRight = (m_flags & wxAUI_NB_RIGHT) != 0;
    for (auto& button : page.buttons)
    {
        const wxBitmapBundle* const bb = GetButtonBitmapBundle(button);
        if (!bb)
            continue;

        wxBitmap bmp = bb->GetBitmapFor(wnd);

        if (rotated)
            bmp = wxBitmap(bmp.ConvertToImage().Rotate90(isRight));

        int offsetY = tab_y-1;
        if (m_flags & wxAUI_NB_BOTTOM)
            offsetY = 1;

        wxRect rect;
        if (m_flags & wxAUI_NB_LEFT)
        {
            int offsetX = tab_x-1;
            rect = wxRect(offsetX + (tab_width/2) - (bmp.GetLogicalHeight()/2),
                          tab_y + 2,
                          tab_width,
                          buttonsWidth);
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            int offsetX = tab_x-1;
            rect = wxRect(offsetX + (tab_width/2) - (bmp.GetLogicalHeight()/2),
                          tab_y + tab_height - buttonsWidth - 1,
                          tab_width,
                          buttonsWidth);
        }
        else
        {
            rect = wxRect(buttonX,
                          offsetY + (tab_height/2) - (bmp.GetLogicalHeight()/2),
                          bmp.GetLogicalWidth(),
                          tab_height);
        }

        IndentPressedBitmap(wnd, &rect, button.curState);
        dc.DrawBitmap(bmp, rect.x, rect.y, true);

        button.rect = rect;
        buttonX += bmp.GetLogicalWidth();
    }

    wxString draw_text;
    if (m_flags & wxAUI_NB_LEFT)
    {
        draw_text = wxAuiChopText(dc,
                                  caption,
                                  tab_height - (tab_y+tab_height-text_offset) - buttonsWidth);
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        draw_text = wxAuiChopText(dc,
                                  caption,
                                  tab_height - (text_offset-tab_y) - buttonsWidth);
    }
    else
    {
        draw_text = wxAuiChopText(dc,
                                  caption,
                                  tab_width - (text_offset-tab_x) - buttonsWidth);
    }

    // draw tab text
    wxColor font_color = wxSystemSettings::GetColour(
        page.active ? wxSYS_COLOUR_CAPTIONTEXT : wxSYS_COLOUR_INACTIVECAPTIONTEXT);
    wxEnsureSufficientContrast(&font_color, back_color);
    dc.SetTextForeground(font_color);
    if (m_flags & wxAUI_NB_LEFT)
    {
        dc.DrawRotatedText(draw_text,
                           drawn_tab_xoff + (drawn_tab_height/2) - (textx/2) - 1,
                           text_offset,
                           text_angle);
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        dc.DrawRotatedText(draw_text,
                           drawn_tab_xoff - (drawn_tab_height/2) + (textx/2) + 3,
                           text_offset,
                           text_angle);
    }
    else if (m_flags & wxAUI_NB_BOTTOM)
    {
        dc.DrawRotatedText(draw_text,
                           text_offset,
                           drawn_tab_yoff + (drawn_tab_height/2) - (texty/2),
                           text_angle);
    }
    else //if (m_flags & wxAUI_NB_TOP)
    {
        dc.DrawRotatedText(draw_text,
                           text_offset,
                           drawn_tab_yoff + (drawn_tab_height/2) - (texty/2) - 1,
                           text_angle);
    }

    // draw focus rectangle except under macOS where it looks out of place
#ifndef __WXOSX__
    if (page.active && (wnd->FindFocus() == wnd))
    {
        wxRect focusRectText;
        if (m_flags & wxAUI_NB_LEFT)
        {
            focusRectText = wxRect((drawn_tab_xoff + (drawn_tab_height/2) - (textx/2) - 1),
                                   text_offset - selected_texty - 1,
                                   selected_textx,
                                   selected_texty);
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            focusRectText = wxRect((drawn_tab_xoff - (drawn_tab_height/2) - (textx/2) - 1),
                                   text_offset + 1,
                                   selected_textx,
                                   selected_texty);
        }
        else
        {
            focusRectText = wxRect(text_offset,
                                   (drawn_tab_yoff + (drawn_tab_height/2) - (texty/2) - 1),
                                   selected_textx,
                                   selected_texty);
        }

        wxRect focusRect;
        wxRect focusRectBitmap;

        if (page.bitmap.IsOk())
        {
            const wxBitmap bitmap = page.bitmap.GetBitmapFor(wnd);

            if (m_flags & wxAUI_NB_LEFT)
            {
                focusRectBitmap = wxRect(drawn_tab_xoff + (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2),
                                         bitmap_offset,
                                         bitmap.GetLogicalWidth(),
                                         bitmap.GetLogicalHeight());
            }
            else if (m_flags & wxAUI_NB_RIGHT)
            {
                focusRectBitmap = wxRect(drawn_tab_xoff - (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2) + 1,
                                         bitmap_offset,
                                         bitmap.GetLogicalWidth(),
                                         bitmap.GetLogicalHeight());
            }
            else
            {
                focusRectBitmap = wxRect(bitmap_offset,
                                         drawn_tab_yoff + (drawn_tab_height/2) - (bitmap.GetLogicalHeight()/2),
                                         bitmap.GetLogicalWidth(),
                                         bitmap.GetLogicalHeight());
            }
        }

        if (page.bitmap.IsOk() && draw_text.IsEmpty())
            focusRect = focusRectBitmap;
        else if (!page.bitmap.IsOk() && !draw_text.IsEmpty())
            focusRect = focusRectText;
        else if (page.bitmap.IsOk() && !draw_text.IsEmpty())
            focusRect = focusRectText.Union(focusRectBitmap);

        focusRect.Inflate(2, 2);

        wxRendererNative::Get().DrawFocusRect(wnd, dc, focusRect, 0);
    }
#endif // !__WXOSX__

    page.rect = wxRect(tab_x, tab_y, tab_width, tab_height);

    return xExtent;
}

int wxAuiGenericTabArt::GetIndentSize()
{
    return wxWindow::FromDIP(5, nullptr);
}

wxSize wxAuiGenericTabArt::GetPageTabSize(
                                      wxReadOnlyDC& dc,
                                      wxWindow* wnd,
                                      const wxAuiNotebookPage& page,
                                      int* x_extent)
{
    wxCoord measured_textx, measured_texty;

    dc.SetFont(m_measuringFont);
    dc.GetTextExtent(page.caption, &measured_textx, nullptr);

    dc.GetTextExtent(wxT("ABCDEFXj"), nullptr, &measured_texty);

    // add padding around the text
    wxCoord tab_width = measured_textx;
    wxCoord tab_height = measured_texty;

    // add space for the buttons, if any
    for (const auto& button : page.buttons)
    {
        if (const wxBitmapBundle* bmp = GetButtonBitmapBundle(button))
        {
            tab_width += bmp->GetBitmapFor(wnd).GetLogicalWidth() + wnd->FromDIP(3);
        }
    }

    // if there's a bitmap, add space for it
    if (page.bitmap.IsOk())
    {
        // we need the correct size of the bitmap to be used on this window in
        // logical dimensions for drawing
        const wxSize bitmapSize = page.bitmap.GetPreferredLogicalSizeFor(wnd);

        // increase by bitmap plus right side bitmap padding
        tab_width += bitmapSize.x + wnd->FromDIP(3);
        tab_height = wxMax(tab_height, bitmapSize.y);
    }

    // add padding
    wxSize padding = wnd->FromDIP(wxSize(16, 10));
    tab_width  += padding.x;
    tab_height += padding.y;

    if (m_flags & wxAUI_NB_TAB_FIXED_WIDTH)
    {
        tab_width = m_fixedTabWidth;
    }

    if (x_extent)
        *x_extent = tab_width;

    if (!IsVertical())
        return wxSize(tab_height, tab_width);

    return wxSize(tab_width, tab_height);
}


int wxAuiGenericTabArt::GetBestTabCtrlSize(wxWindow* wnd,
                                           const wxAuiNotebookPageArray& pages,
                                           const wxSize& requiredBmp_size)
{
    wxInfoDC dc(wnd);
    dc.SetFont(m_measuringFont);

    // sometimes a standard bitmap size needs to be enforced, especially
    // if some tabs have bitmaps and others don't.  This is important because
    // it prevents the tab control from resizing when tabs are added.
    wxBitmapBundle measureBmp;
    if (requiredBmp_size.IsFullySpecified())
    {
        measureBmp = wxBitmap(requiredBmp_size.x, requiredBmp_size.y);
    }

    // we don't use the caption text because we don't
    // want tab heights to be different in the case
    // of a very short piece of text on one tab and a very
    // tall piece of text on another tab
    const wxString measureText(wxT("ABCDEFGHIj"));

    int max_strip_size = 0;
    size_t i, page_count = pages.GetCount();
    for (i = 0; i < page_count; ++i)
    {
        // Make a copy of the page as we modify it below.
        wxAuiNotebookPage page = pages.Item(i);

        if (measureBmp.IsOk())
            page.bitmap = measureBmp;

        page.caption = measureText;
        page.active = true;

        wxSize s = GetPageTabSize(dc, wnd, page);

        // For TOP/BOTTOM (IsVertical=true): s.y is the tab height
        // For LEFT/RIGHT (IsVertical=false): s.x is the tab strip width
        if (IsVertical())
            max_strip_size = wxMax(max_strip_size, s.y);
        else
            max_strip_size = wxMax(max_strip_size, s.x);
    }

    return max_strip_size+2;
}

bool wxAuiGenericTabArt::IsVertical() const
{
    if ( m_flags & ( wxAUI_NB_LEFT | wxAUI_NB_RIGHT ) )
        return false;
    return ( m_flags & ( wxAUI_NB_BOTTOM | wxAUI_NB_TOP ) ) != 0;
}

void wxAuiGenericTabArt::SetColour(const wxColour& colour)
{
    m_baseColour = colour;
    m_borderPen = wxPen(m_baseColour.ChangeLightness(75));
    m_baseColourPen = wxPen(m_baseColour);
    m_baseColourBrush = wxBrush(m_baseColour);
}

void wxAuiGenericTabArt::SetActiveColour(const wxColour& colour)
{
    m_activeColour = colour;
}

// -- wxAuiSimpleTabArt class implementation --

wxAuiSimpleTabArt::wxAuiSimpleTabArt()
    : wxAuiTabArtBase()
{
    wxColour baseColour = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);

    wxColour backgroundColour = baseColour;
    wxColour normaltabColour = baseColour;
    wxColour selectedtabColour = *wxWHITE;

    m_bkBrush = wxBrush(backgroundColour);
    m_normalBkBrush = wxBrush(normaltabColour);
    m_normalBkPen = wxPen(normaltabColour);
    m_selectedBkBrush = wxBrush(selectedtabColour);
    m_selectedBkPen = wxPen(selectedtabColour);

    InitBitmaps();
}

wxColour
wxAuiSimpleTabArt::GetButtonColour(wxAuiButtonId WXUNUSED(button),
                                   wxAuiPaneButtonState state) const
{
    return state == wxAUI_BUTTON_STATE_DISABLED ? wxColour(128,128,128)
                                                : *wxBLACK;
}

wxAuiTabArt* wxAuiSimpleTabArt::Clone()
{
    return new wxAuiSimpleTabArt(*this);
}

void wxAuiSimpleTabArt::SetColour(const wxColour& colour)
{
    m_bkBrush = wxBrush(colour);
    m_normalBkBrush = wxBrush(colour);
    m_normalBkPen = wxPen(colour);
}

void wxAuiSimpleTabArt::SetActiveColour(const wxColour& colour)
{
    m_selectedBkBrush = wxBrush(colour);
    m_selectedBkPen = wxPen(colour);
}

void wxAuiSimpleTabArt::DrawBackground(wxDC& dc,
                                       wxWindow* WXUNUSED(wnd),
                                       const wxRect& rect)
{
    // draw background
    dc.SetBrush(m_bkBrush);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(-1, -1, rect.GetWidth()+2, rect.GetHeight()+2);

    // draw base line
    dc.SetPen(*wxGREY_PEN);
    if (m_flags & wxAUI_NB_LEFT)
        dc.DrawLine(rect.GetWidth()-1, 0, rect.GetWidth()-1, rect.GetHeight());
    else if (m_flags & wxAUI_NB_RIGHT)
        dc.DrawLine(0, 0, 0, rect.GetHeight());
    else if (m_flags & wxAUI_NB_BOTTOM)
        dc.DrawLine(0, 0, rect.GetWidth(), 0);
    else //if (m_flags & wxAUI_NB_TOP)
        dc.DrawLine(0, rect.GetHeight()-1, rect.GetWidth(), rect.GetHeight()-1);
}


// DrawTab() draws an individual tab.
//
// dc       - output dc
// in_rect  - rectangle the tab should be confined to
// caption  - tab's caption
// active   - whether or not the tab is active
// out_rect - actual output rectangle
// x_extent - the advance x; where the next tab should start

void wxAuiSimpleTabArt::DrawTab(wxDC& dc,
                                wxWindow* wnd,
                                const wxAuiNotebookPage& page,
                                const wxRect& in_rect,
                                int close_button_state,
                                wxRect* out_tab_rect,
                                wxRect* out_button_rect,
                                int* x_extent)
{
    wxCoord normal_textx, normal_texty;
    wxCoord selected_textx, selected_texty;
    wxCoord textx, texty;

    // if the caption is empty, measure some temporary text
    wxString caption = page.caption;
    if (caption.empty())
        caption = wxT("Xj");

    dc.SetFont(m_selectedFont);
    dc.GetTextExtent(caption, &selected_textx, &selected_texty);

    dc.SetFont(m_normalFont);
    dc.GetTextExtent(caption, &normal_textx, &normal_texty);

    // Check if we need whole-tab rotation
    bool useRotation = false;
    bool isLeft = false;
    int savedFlags = m_flags;
    if ((m_flags & wxAUI_NB_LEFT) || (m_flags & wxAUI_NB_RIGHT))
    {
        isLeft = (m_flags & wxAUI_NB_LEFT) != 0;
        useRotation = true;
    }

    // figure out the size of the tab
    wxSize tab_size = GetTabSize(dc,
                                 wnd,
                                 page.caption,
                                 page.bitmap,
                                 page.active,
                                 close_button_state,
                                 x_extent);

    wxCoord tab_height, tab_width, tab_x, tab_y;
    if (useRotation)
    {
        // For LEFT/RIGHT: draw into a memory DC as a TOP tab, then rotate
        tab_height = tab_size.y;  // long dimension
        tab_width = tab_size.x;   // strip width
        tab_x = in_rect.x + (isLeft ? in_rect.width - tab_width - 1 : -1);
        tab_y = in_rect.y;

        wxCoord screen_tab_x = tab_x;
        wxCoord screen_tab_y = tab_y;
        wxCoord screen_tab_width = tab_width;
        wxCoord screen_tab_height = tab_height;

        // Virtual TOP in_rect: width = long dim, height = strip width
        wxRect virtual_in_rect(0, 0, tab_height, tab_width);

        // Create bitmap
        wxBitmap bmp(tab_height, tab_width, 32);
        wxMemoryDC memDC(bmp);
        memDC.SetBackground(*wxTRANSPARENT_BRUSH);
        memDC.Clear();

        // Force TOP — recursive call won't re-enter rotation block
        m_flags = wxAUI_NB_TOP;

        wxRect dummyRect;
        DrawTab(memDC, wnd, page, virtual_in_rect,
                close_button_state, &dummyRect, &dummyRect, x_extent);

        memDC.SelectObject(wxNullBitmap);
        m_flags = savedFlags;

        // Rotate and blit
        wxImage img = bmp.ConvertToImage();
        if (isLeft)
            img = img.Rotate90(false);
        else
            img = img.Rotate90(true);

        dc.DrawBitmap(wxBitmap(img), screen_tab_x, screen_tab_y, true);

        *out_tab_rect = wxRect(screen_tab_x, screen_tab_y,
                               screen_tab_width, screen_tab_height);

        return;
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        wxSwap(selected_textx, selected_texty);
        wxSwap(normal_textx, normal_texty);

        tab_height = tab_size.y;
        tab_width = tab_size.x;
        tab_x = in_rect.x - 1;
        tab_y = in_rect.y;
    }
    else if (m_flags & wxAUI_NB_LEFT)
    {
        wxSwap(selected_textx, selected_texty);
        wxSwap(normal_textx, normal_texty);

        tab_height = tab_size.y;
        tab_width = tab_size.x;
        tab_x = in_rect.x + in_rect.width - tab_width;
        tab_y = in_rect.y;
    }
    else if (m_flags & wxAUI_NB_BOTTOM)
    {
        tab_height = tab_size.y;
        tab_width = tab_size.x;
        tab_x = in_rect.x;
        tab_y = in_rect.y - 1;
    }
    else //if (m_flags & wxAUI_NB_TOP)
    {
        tab_height = tab_size.y;
        tab_width = tab_size.x;
        tab_x = in_rect.x;
        tab_y = in_rect.y + in_rect.height - tab_height;
    }

    caption = page.caption;

    // select pen, brush and font for the tab to be drawn

    if (page.active)
    {
        dc.SetPen(m_selectedBkPen);
        dc.SetBrush(m_selectedBkBrush);
        dc.SetFont(m_selectedFont);
        textx = selected_textx;
        texty = selected_texty;
    }
    else
    {
        dc.SetPen(m_normalBkPen);
        dc.SetBrush(m_normalBkBrush);
        dc.SetFont(m_normalFont);
        textx = normal_textx;
        texty = normal_texty;
    }


    // -- draw line --
    int text_angle = 0;
    wxPoint points[7];
    if (m_flags & wxAUI_NB_BOTTOM)
    {
        points[0] = wxPoint(tab_x,                  tab_y + 1);
        points[1] = wxPoint(tab_x + tab_height - 3, tab_y + tab_height - 2);
        points[2] = wxPoint(tab_x + tab_height + 3, tab_y + tab_height);
        points[3] = wxPoint(tab_x + tab_width - 2,  tab_y + tab_height);
        points[4] = wxPoint(tab_x + tab_width,      tab_y + tab_height - 2);
        points[5] = wxPoint(tab_x + tab_width,      tab_y + 1);
        points[6] = points[0];
    }
    else if (m_flags & wxAUI_NB_LEFT)
    {
        text_angle = 90;

        points[0] = wxPoint(tab_x + tab_width - 1,  tab_y + tab_height);
        points[1] = wxPoint(tab_x + 2,              tab_y + tab_height - tab_width + 3);
        points[2] = wxPoint(tab_x,                  tab_y + tab_height - tab_width - 3);
        points[3] = wxPoint(tab_x,                  tab_y + 2);
        points[4] = wxPoint(tab_x + 2,              tab_y);
        points[5] = wxPoint(tab_x + tab_width - 1,  tab_y);
        points[6] = points[0];
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        text_angle = 270;

        points[0] = wxPoint(tab_x + 1,              tab_y);
        points[1] = wxPoint(tab_x + tab_width - 2,  tab_y + tab_width - 3);
        points[2] = wxPoint(tab_x + tab_width,      tab_y + tab_width + 3);
        points[3] = wxPoint(tab_x + tab_width,      tab_y + tab_height - 2);
        points[4] = wxPoint(tab_x + tab_width - 2,  tab_y + tab_height);
        points[5] = wxPoint(tab_x + 1,              tab_y + tab_height);
        points[6] = points[0];
    }
    else //if (m_flags & wxAUI_NB_TOP)
    {
        points[0] = wxPoint(tab_x,                  tab_y + tab_height - 1);
        points[1] = wxPoint(tab_x + tab_height - 3, tab_y + 2);
        points[2] = wxPoint(tab_x + tab_height + 3, tab_y);
        points[3] = wxPoint(tab_x + tab_width - 2,  tab_y);
        points[4] = wxPoint(tab_x + tab_width,      tab_y + 2);
        points[5] = wxPoint(tab_x + tab_width,      tab_y + tab_height - 1);
        points[6] = points[0];
    }

    wxDCClipper clip(dc, in_rect);

    dc.DrawPolygon(WXSIZEOF(points) - 1, points);

    dc.SetPen(*wxGREY_PEN);

    //dc.DrawLines(active ? WXSIZEOF(points) - 1 : WXSIZEOF(points), points);
    dc.DrawLines(WXSIZEOF(points), points);


    int text_offset;

    int close_button_width = 0;

    // draw close button if necessary
    if (close_button_state != wxAUI_BUTTON_STATE_HIDDEN)
    {
        wxBitmapBundle bb(page.active ? m_activeCloseBmp
                                            : m_disabledCloseBmp);

        wxBitmap bmp = bb.GetBitmapFor(wnd);

        if (m_flags & wxAUI_NB_LEFT)
        {
            bmp = wxBitmap(bmp.ConvertToImage().Rotate90(false));

            int offsetX = tab_x-1;
            wxRect rect(offsetX + (tab_width/2) - (bmp.GetLogicalHeight()/2),
                        tab_y + 2,
                        tab_width,
                        bmp.GetLogicalWidth());

            IndentPressedBitmap(wnd, &rect, close_button_state);
            DrawButtonBitmap(dc, rect, bmp, close_button_state);

            *out_button_rect = rect;
            close_button_width = bmp.GetLogicalWidth();
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            bmp = wxBitmap(bmp.ConvertToImage().Rotate90(true));

            int offsetX = tab_x-1;
            wxRect rect(offsetX + (tab_width/2) - (bmp.GetLogicalHeight()/2),
                        tab_y + tab_height - bmp.GetLogicalWidth() - 1,
                        tab_width,
                        bmp.GetLogicalWidth());

            IndentPressedBitmap(wnd, &rect, close_button_state);
            DrawButtonBitmap(dc, rect, bmp, close_button_state);

            *out_button_rect = rect;
            close_button_width = bmp.GetLogicalWidth();
        }
        else
        {
            wxRect rect(tab_x + tab_width - bmp.GetLogicalWidth() - 1,
                        tab_y + (tab_height/2) - (bmp.GetLogicalHeight()/2) + 1,
                        bmp.GetLogicalWidth(),
                        tab_height - 1);

            IndentPressedBitmap(wnd, &rect, close_button_state);
            DrawButtonBitmap(dc, rect, bmp, close_button_state);

            *out_button_rect = rect;
            close_button_width = bmp.GetLogicalWidth();
        }
    }

    if (m_flags & wxAUI_NB_LEFT)
        text_offset = tab_y + tab_height - (tab_height/2) - ((tab_width-close_button_width)/2) + (textx/2);
    else if (m_flags & wxAUI_NB_RIGHT)
        text_offset = tab_y + (tab_height/2) + ((tab_width-close_button_width)/2) - (textx/2);
    else
        text_offset = tab_x + (tab_height/2) + ((tab_width-close_button_width)/2) - (textx/2);

    // Clamp text_offset to keep text within the tab bounds
    if (m_flags & wxAUI_NB_LEFT)
    {
        // For LEFT (angle=90): text draws upward from text_offset
        // Ensure text top doesn't go above tab, and text bottom doesn't exceed tab
        if (text_offset > tab_y + tab_height)
            text_offset = tab_y + tab_height;
        if (text_offset - textx < tab_y)
            text_offset = tab_y + textx;
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        // For RIGHT (angle=270): text draws downward from text_offset
        // Ensure text doesn't start above tab or extend below tab
        if (text_offset < tab_y)
            text_offset = tab_y;
        if (text_offset + textx > tab_y + tab_height)
            text_offset = tab_y + tab_height - textx;
    }
    else
    {
        if (text_offset < tab_x + tab_height)
            text_offset = tab_x + tab_height;
    }

    // chop text if necessary
    wxString draw_text;
    if (m_flags & wxAUI_NB_LEFT)
    {
        draw_text = wxAuiChopText(dc,
                      caption,
                      tab_height - (tab_y+tab_height-text_offset) - close_button_width);
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        draw_text = wxAuiChopText(dc,
                      caption,
                      tab_height - (text_offset-tab_y) - close_button_width);
    }
    else
    {
        draw_text = wxAuiChopText(dc,
                      caption,
                      tab_width - (text_offset-tab_x) - close_button_width);
    }

    // draw tab text
    wxColor back_color = dc.GetBrush().GetColour();
    wxColor font_color = wxSystemSettings::GetColour(
        page.active ? wxSYS_COLOUR_CAPTIONTEXT : wxSYS_COLOUR_INACTIVECAPTIONTEXT);
    wxEnsureSufficientContrast(&font_color, back_color);
    dc.SetTextForeground(font_color);

    if (m_flags & wxAUI_NB_LEFT)
    {
        dc.DrawRotatedText(draw_text,
                           tab_x + (tab_width/2) - (textx/2) - 1,
                           text_offset,
                           text_angle);
    }
    else if (m_flags & wxAUI_NB_RIGHT)
    {
        dc.DrawRotatedText(draw_text,
                           tab_x + (tab_width/2) + (textx/2) + 2,
                           text_offset,
                           text_angle);
    }
    else
    {
        const auto textY = tab_y + (tab_height - texty) / 2 + 1;
        dc.DrawRotatedText(draw_text, text_offset, textY, text_angle);
    }


    // draw focus rectangle except under macOS where it looks out of place
#ifndef __WXOSX__
    if (page.active && (wnd->FindFocus() == wnd))
    {
        wxRect focusRect;
        if (m_flags & wxAUI_NB_LEFT)
        {
            focusRect = wxRect(tab_x + (tab_width/2) - (texty/2),
                               text_offset - selected_textx - 1,
                               selected_texty,
                               selected_textx);
        }
        else if (m_flags & wxAUI_NB_RIGHT)
        {
            focusRect = wxRect(tab_x + (tab_width/2) - (texty/2),
                               text_offset + 1,
                               selected_texty,
                               selected_textx);
        }
        else
        {
            focusRect = wxRect(text_offset,
                               tab_y + (tab_height - selected_texty) / 2 + 1,
                               selected_textx,
                               selected_texty);
        }

        focusRect.Inflate(2, 2);

        wxRendererNative::Get().DrawFocusRect(wnd, dc, focusRect, 0);
    }
#endif // !__WXOSX__

    *out_tab_rect = wxRect(tab_x, tab_y, tab_width, tab_height);
}

int wxAuiSimpleTabArt::GetIndentSize()
{
    return 0;
}

wxSize wxAuiSimpleTabArt::GetTabSize(wxReadOnlyDC& dc,
                                     wxWindow* wnd,
                                     const wxString& caption,
                                     const wxBitmapBundle& WXUNUSED(bitmap),
                                     bool WXUNUSED(active),
                                     int close_button_state,
                                     int* x_extent)
{
    wxCoord measured_textx, measured_texty;

    dc.SetFont(m_measuringFont);
    dc.GetTextExtent(caption, &measured_textx, &measured_texty);

    wxCoord tab_height = measured_texty + wnd->FromDIP(4);
    wxCoord tab_width = measured_textx + tab_height + wnd->FromDIP(5);

    if (close_button_state != wxAUI_BUTTON_STATE_HIDDEN)
    {
        // increase by button size plus the padding
        tab_width += m_activeCloseBmp.GetBitmapFor(wnd).GetLogicalWidth() + wnd->FromDIP(3);
    }

    if (m_flags & wxAUI_NB_TAB_FIXED_WIDTH)
    {
        tab_width = m_fixedTabWidth;
    }

    *x_extent = tab_width - (tab_height/2) - 1;

    if (!IsVertical())
        return wxSize(tab_height, tab_width);

    return wxSize(tab_width, tab_height);
}


void
wxAuiSimpleTabArt::DrawButtonBitmap(wxDC& dc,
                                    const wxRect& rect,
                                    const wxBitmap& bmp,
                                    int button_state)
{
    if (button_state & wxAUI_BUTTON_STATE_HOVER ||
        button_state & wxAUI_BUTTON_STATE_PRESSED)
    {
        const wxColour bkcolour = *wxWHITE;
        dc.SetBrush(wxBrush(bkcolour.ChangeLightness(120)));
        dc.SetPen(wxPen(bkcolour.ChangeLightness(75)));

        // draw the background behind the button
        dc.DrawRectangle(rect.x, rect.y, bmp.GetLogicalWidth(), bmp.GetLogicalHeight());
    }

    // draw the button itself
    dc.DrawBitmap(bmp, rect.x, rect.y, true);
}

int wxAuiSimpleTabArt::GetBestTabCtrlSize(wxWindow* wnd,
                                          const wxAuiNotebookPageArray& WXUNUSED(pages),
                                          const wxSize& WXUNUSED(requiredBmp_size))
{
    wxInfoDC dc(wnd);
    dc.SetFont(m_measuringFont);
    int x_ext = 0;
    wxSize s = GetTabSize(dc,
                          wnd,
                          wxT("ABCDEFGHIj"),
                          wxNullBitmap,
                          true,
                          wxAUI_BUTTON_STATE_HIDDEN,
                          &x_ext);

    // For TOP/BOTTOM (IsVertical=true): s.y is the tab height (correct)
    // For LEFT/RIGHT (IsVertical=false): s.x is the tab strip width
    if (IsVertical())
        return s.y+3;
    else
        return s.x+3;
}

bool wxAuiSimpleTabArt::IsVertical() const
{
    if ( m_flags & ( wxAUI_NB_LEFT | wxAUI_NB_RIGHT ) )
        return false;
    return ( m_flags & ( wxAUI_NB_BOTTOM | wxAUI_NB_TOP ) ) != 0;
}

#endif // wxUSE_AUI
