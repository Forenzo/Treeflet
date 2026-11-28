#pragma once

// First implementation: a modal editor and a document-embedded PNG preview with
// editable vector data. No sidecar files and no change to the CTS file version.
struct TouchInkPanel : wxPanel {
    touchink::Drawing drawing;
    std::vector<touchink::Drawing> history;
    uint32_t colour = 0x173b75;
    int thickness = 3;
    bool eraser = false, highlighter = false, active = false;
    size_t points = 0;

    TouchInkPanel(wxWindow *parent, touchink::Drawing initial)
        : wxPanel(parent), drawing(std::move(initial)), points(touchink::PointCount(drawing)) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent &) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(wxColour(225, 225, 225)));
            dc.Clear();
            auto r = Paper();
            if (r.width <= 0 || r.height <= 0) return;
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(*wxWHITE_BRUSH);
            dc.DrawRectangle(r);
            const double scale = r.width / static_cast<double>(drawing.paper_width);
            std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
            if (gc) {
                gc->Clip(r.x, r.y, r.width, r.height);
                gc->Translate(r.x, r.y);
                gc->Scale(scale, scale);
                RenderSmooth(*gc, drawing);
            } else {
                dc.SetDeviceOrigin(r.x, r.y);
                dc.SetUserScale(scale, scale);
                Render(dc, drawing);
            }
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent &e) { Refresh(); e.Skip(); });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent &e) {
            if (active || !Paper().Contains(e.GetPosition())) return;
            if (!eraser && (drawing.size() >= touchink::max_strokes ||
                            points >= touchink::max_points)) return;
            Remember();
            active = true;
            CaptureMouse();
            auto p = ToPoint(e.GetPosition());
            if (eraser) Erase(p);
            else {
                drawing.push_back(highlighter ?
                    touchink::Stroke{touchink::highlighter_rgb, touchink::highlighter_width,
                                     {p}, touchink::highlighter_opacity} :
                    touchink::Stroke{colour, thickness, {p}});
                ++points;
            }
            Refresh(false);
        });
        Bind(wxEVT_MOTION, [this](wxMouseEvent &e) {
            if (!active || !e.LeftIsDown()) return;
            AddPoint(e.GetPosition());
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent &e) {
            if (!active) return;
            AddPoint(e.GetPosition());
            active = false;
            if (HasCapture()) ReleaseMouse();
        });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent &) { active = false; });
    }
    wxRect Paper() const {
        auto s = GetClientSize();
        double scale = std::min(s.x / static_cast<double>(drawing.paper_width),
                                s.y / static_cast<double>(drawing.paper_height));
        int w = static_cast<int>(drawing.paper_width * scale);
        int h = static_cast<int>(drawing.paper_height * scale);
        return {(s.x-w)/2, (s.y-h)/2, w, h};
    }
    touchink::Point ToPoint(wxPoint p) const {
        auto r = Paper();
        double scale = std::max(1, r.width) / static_cast<double>(drawing.paper_width);
        return {std::clamp(static_cast<int>((p.x-r.x)/scale), 0, drawing.paper_width-1),
                std::clamp(static_cast<int>((p.y-r.y)/scale), 0, drawing.paper_height-1)};
    }
    void Remember() {
        if (history.size() >= 12) history.erase(history.begin());
        history.push_back(drawing);
    }
    void UndoStroke() {
        if (active || history.empty()) return;
        drawing = std::move(history.back());
        history.pop_back();
        points = touchink::PointCount(drawing);
        Refresh(false);
    }
    bool ChangePaperSize(int w, int h) {
        if (active) return false;
        auto resized = drawing;
        if (!touchink::ResizePaper(resized, w, h)) return false;
        if (w == drawing.paper_width && h == drawing.paper_height) return true;
        Remember();
        drawing = std::move(resized);
        Refresh(false);
        return true;
    }
    void ClearInk() {
        if (active || drawing.empty()) return;
        Remember();
        drawing.clear();
        points = 0;
        Refresh(false);
    }
    void Erase(touchink::Point p) {
        std::erase_if(drawing, [&](const auto &s) { return touchink::Hits(s, p); });
        points = touchink::PointCount(drawing);
    }
    void AddPoint(wxPoint pos) {
        auto p = ToPoint(pos);
        if (eraser) Erase(p);
        else if (!drawing.empty() && points < touchink::max_points) {
            auto &v = drawing.back().points;
            if (v.back().x == p.x && v.back().y == p.y) return;
            v.push_back(p);
            ++points;
        }
        Refresh(false);
    }
    static void Render(wxDC &dc, const touchink::Drawing &d) {
        for (const auto &s : d) {
            if (s.points.empty()) continue;
            auto blend = [&](unsigned channel) {
                return (channel * s.opacity + 255u * (255u-s.opacity)) / 255u;
            };
            wxColour col(blend((s.rgb >> 16) & 255), blend((s.rgb >> 8) & 255),
                         blend(s.rgb & 255));
            wxPen pen(col, s.thickness);
            pen.SetCap(wxCAP_ROUND);
            pen.SetJoin(wxJOIN_ROUND);
            dc.SetPen(pen);
            if (s.points.size() == 1) {
                dc.SetBrush(wxBrush(col));
                dc.DrawCircle(s.points[0].x, s.points[0].y, std::max(1, s.thickness/2));
            } else {
                for (size_t i = 1; i < s.points.size(); ++i)
                    dc.DrawLine(s.points[i-1].x, s.points[i-1].y, s.points[i].x, s.points[i].y);
            }
        }
    }
    // Rounded quadratic interpolation through midpoints: preserve original samples
    // and avoid overshoot, including on sharp changes of direction.
    static void RenderSmooth(wxGraphicsContext &gc, const touchink::Drawing &d) {
        gc.SetAntialiasMode(wxANTIALIAS_DEFAULT);
        for (const auto &s : d) {
            if (s.points.empty()) continue;
            wxColour col((s.rgb >> 16) & 255, (s.rgb >> 8) & 255, s.rgb & 255, s.opacity);
            wxPen pen(col, s.thickness);
            pen.SetCap(wxCAP_ROUND);
            pen.SetJoin(wxJOIN_ROUND);
            gc.SetPen(pen);
            const auto &p = s.points;
            if (p.size() == 1) {
                gc.SetPen(*wxTRANSPARENT_PEN);
                gc.SetBrush(wxBrush(col));
                double r = s.thickness / 2.0;
                gc.DrawEllipse(p[0].x-r, p[0].y-r, r*2, r*2);
            } else {
                auto path = gc.CreatePath();
                path.MoveToPoint(p.front().x, p.front().y);
                for (size_t i = 1; i + 1 < p.size(); ++i) {
                    double x = (p[i].x + p[i+1].x) / 2.0;
                    double y = (p[i].y + p[i+1].y) / 2.0;
                    path.AddQuadCurveToPoint(p[i].x, p[i].y, x, y);
                }
                path.AddLineToPoint(p.back().x, p.back().y);
                gc.StrokePath(path);
            }
        }
    }
    touchink::Bytes Preview() const { return MakePreview(drawing); }
    static touchink::Bytes MakePreview(const touchink::Drawing &drawing) {
        // Higher-resolution preview, same logical ink coordinates and same displayed size.
        wxBitmap bitmap(drawing.paper_width * 2, drawing.paper_height * 2, 24);
        if (!bitmap.IsOk()) return {};
        {
            wxMemoryDC dc(bitmap);
            dc.SetBackground(*wxWHITE_BRUSH);
            dc.Clear();
            {
                std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
                if (gc) {
                    gc->Scale(2.0, 2.0);
                    RenderSmooth(*gc, drawing);
                } else {
                    dc.SetUserScale(2.0, 2.0);
                    Render(dc, drawing);
                }
            }
            dc.SelectObject(wxNullBitmap);
        }
        auto bytes = ConvertWxImageToBuffer(bitmap.ConvertToImage(), wxBITMAP_TYPE_PNG);
        if (!touchink::Embed(bytes, drawing)) return {};
        return bytes;
    }
};

struct TouchInkDialog : wxDialog {
    TouchInkPanel *paper;
    TouchInkDialog(wxWindow *parent, touchink::Drawing initial)
        : wxDialog(parent, wxID_ANY, _("Drawing cell"), wxDefaultPosition, wxDefaultSize,
                   wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER) {
        auto *outer = new wxBoxSizer(wxVERTICAL);
        auto *tools = new wxBoxSizer(wxHORIZONTAL);
        auto *pen = new wxButton(this, wxID_ANY, _("Pen"));
        auto *erase = new wxButton(this, wxID_ANY, _("Eraser"));
        auto *highlight = new wxButton(this, wxID_ANY, _("Highlighter"));
        auto *undo = new wxButton(this, wxID_ANY, _("Undo"));
        auto *clear = new wxButton(this, wxID_ANY, _("Clear"));
        auto *picker = new wxColourPickerCtrl(this, wxID_ANY, wxColour(23,59,117));
        auto *size = new wxChoice(this, wxID_ANY);
        for (const auto *label : {"2", "3", "5", "8", "12"}) size->Append(label);
        size->SetSelection(1);
        for (auto *button : {pen, erase, undo, clear}) tools->Add(button, 0, wxALL, 2);
        tools->Add(picker, 0, wxALL | wxALIGN_CENTER_VERTICAL, 2);
        tools->Add(size, 0, wxALL | wxALIGN_CENTER_VERTICAL, 2);
        outer->Add(tools, 0, wxEXPAND);
        auto *paperTools = new wxBoxSizer(wxHORIZONTAL);
        auto *resize = new wxButton(this, wxID_ANY, _("Paper size..."));
        paperTools->Add(highlight, 0, wxALL, 2);
        paperTools->Add(resize, 0, wxALL, 2);
        auto *paperSize = new wxStaticText(this, wxID_ANY, wxEmptyString);
        paperTools->Add(paperSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 4);
        outer->Add(paperTools, 0, wxEXPAND);
        paper = new TouchInkPanel(this, std::move(initial));
        auto updateSize = [this, paperSize]() {
            paperSize->SetLabel(wxString::Format("%d x %d", paper->drawing.paper_width,
                                               paper->drawing.paper_height));
            Layout();
        };
        updateSize();
        resize->Bind(wxEVT_BUTTON, [this, updateSize](wxCommandEvent &) {
            auto w = wxGetNumberFromUser(_("Set the logical paper width."), _("Width"),
                _("Paper size"), paper->drawing.paper_width, touchink::min_dimension,
                touchink::max_dimension, this);
            if (w < 0) return;
            auto h = wxGetNumberFromUser(_("Set the logical paper height."), _("Height"),
                _("Paper size"), paper->drawing.paper_height, touchink::min_dimension,
                touchink::max_dimension, this);
            if (h < 0) return;
            if (!paper->ChangePaperSize(static_cast<int>(w), static_cast<int>(h))) {
                wxMessageBox(_("The size would crop existing ink or exceed the paper area limit."),
                             _("Paper size"), wxOK | wxICON_INFORMATION, this);
                return;
            }
            updateSize();
        });
        outer->Add(paper, 1, wxEXPAND | wxALL, 4);
        outer->Add(CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 4);
        SetSizer(outer);
        pen->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
            paper->eraser = false; paper->highlighter = false;
        });
        erase->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
            paper->eraser = true; paper->highlighter = false;
        });
        highlight->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
            paper->eraser = false; paper->highlighter = true;
        });
        undo->Bind(wxEVT_BUTTON, [this, updateSize](wxCommandEvent &) {
            paper->UndoStroke();
            updateSize();
        });
        clear->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) { paper->ClearInk(); });
        picker->Bind(wxEVT_COLOURPICKER_CHANGED, [this](wxColourPickerEvent &e) {
            auto c = e.GetColour();
            paper->colour = (static_cast<uint32_t>(c.Red()) << 16) |
                            (static_cast<uint32_t>(c.Green()) << 8) | c.Blue();
            paper->eraser = false;
            paper->highlighter = false;
        });
        size->Bind(wxEVT_CHOICE, [this](wxCommandEvent &e) {
            constexpr int widths[] = {2, 3, 5, 8, 12};
            if (e.GetSelection() >= 0 && e.GetSelection() < 5)
                paper->thickness = widths[e.GetSelection()];
        });
        auto screen = wxGetClientDisplayRect();
        SetSize(std::min(FromDIP(850), screen.width), std::min(FromDIP(620), screen.height));
        CentreOnParent();
    }
};
