// table_demo — how far AffineUI's CSS table support actually goes.
//
// Five compact probes, each isolating one part of the CSS table model:
//
//   A. Collapsed borders, thead/tbody, zebra rows, right-aligned numbers,
//      a pill badge, and a caption.
//   B. `colspan` in <tbody> only (no rowspan in the same table).
//   C. `rowspan` in <tbody> only.
//   D. `colspan` + `rowspan` in the same grid.
//   E. `border-collapse: separate` + `border-spacing`.
//
// Nothing is interactive on purpose: this is a layout/paint probe, so what
// you see on screen is what the engine can do.

#include <affineui/affineui.h>

#include <sokol_log.h>

static const char* kHtml = R"HTML(
<style>
    body {
        background-color: #f6f7f9;
        color: #1f2328;
        font-size: 13px;
        padding-top: 14px;
        padding-left: 20px;
        padding-right: 20px;
    }
    h1 { font-size: 20px; font-weight: 600; margin-bottom: 4px; }
    .note { color: #59636e; font-size: 12px; margin-bottom: 8px; }
    h2 { font-size: 14px; font-weight: 600; margin-top: 14px; margin-bottom: 4px; }

    table { width: 100%; border-collapse: collapse; }
    caption {
        text-align: left;
        color: #59636e;
        font-size: 11px;
        margin-bottom: 4px;
    }
    th, td {
        text-align: left;
        padding-top: 5px;
        padding-bottom: 5px;
        padding-left: 9px;
        padding-right: 9px;
        border-bottom: 1px solid #d8dee4;
    }
    thead th {
        background-color: #e7ebef;
        font-weight: 600;
        color: #424a53;
        border-bottom: 1px solid #c6cdd5;
    }
    /* Loud stripes: if anything paints, it is unmistakable. */
    tbody tr:nth-child(even) { background-color: #cfe0f5; }
    .num { text-align: right; }
    tfoot td { font-weight: 600; border-top: 1px solid #c6cdd5; }
    .badge {
        display: inline-block;
        padding-top: 1px;
        padding-bottom: 1px;
        padding-left: 7px;
        padding-right: 7px;
        border-radius: 9px;
        font-size: 11px;
        background-color: #dbeafe;
        color: #1d4ed8;
    }
    table.separate {
        border-collapse: separate;
        border-spacing: 5px;
        width: auto;
    }
    table.separate th, table.separate td {
        border: 1px solid #c6cdd5;
        background-color: #ffffff;
        padding-left: 12px;
        padding-right: 12px;
    }
    .probe { color: #0969da; font-size: 11px; }
</style>

<h1>CSS table probes</h1>
<div class="note">A stripes &middot; B colspan &middot; C rowspan &middot; D both &middot; E separate borders</div>

<h2>A. Collapsed borders + zebra + right-aligned numbers</h2>
<table>
    <caption>Enterprise pipeline</caption>
    <thead>
        <tr>
            <th>Account</th><th>Owner</th><th>Stage</th>
            <th class="num">Value</th><th class="num">Delta</th>
        </tr>
    </thead>
    <tbody>
        <tr><td>Aster Freight</td><td>Morgan</td><td><span class="badge">Commit</span></td><td class="num">$42,600</td><td class="num">+8.1%</td></tr>
        <tr><td>Orbit Labs</td><td>Iris</td><td><span class="badge">Legal</span></td><td class="num">$31,200</td><td class="num">+2.4%</td></tr>
        <tr><td>Vertex Medical</td><td>Sam</td><td><span class="badge">Security</span></td><td class="num">$27,900</td><td class="num">-1.2%</td></tr>
        <tr><td>Kestrel Mining</td><td>Dana</td><td><span class="badge">Commit</span></td><td class="num">$19,400</td><td class="num">+0.7%</td></tr>
    </tbody>
    <tfoot>
        <tr><td colspan="3">Total (4 accounts)</td><td class="num">$121,100</td><td class="num">+3.1%</td></tr>
    </tfoot>
</table>

<h2>B. colspan only, in tbody</h2>
<table>
    <thead>
        <tr><th>Step</th><th>Owner</th><th>Window</th><th>Status</th></tr>
    </thead>
    <tbody>
        <tr><td colspan="2">Parse + cascade</td><td>09:00-10:30</td><td>done</td></tr>
        <tr><td>Layout</td><td>Renderer</td><td>10:30-12:00</td><td>done</td></tr>
        <tr><td colspan="3">Paint + composite (spans three)</td><td>done</td></tr>
    </tbody>
</table>

<h2>C. rowspan only, in tbody</h2>
<table>
    <thead>
        <tr><th>Day</th><th>Slot</th><th>Room</th><th>Host</th></tr>
    </thead>
    <tbody>
        <tr><td rowspan="2">Mon</td><td>Standup</td><td>3A</td><td>Morgan</td></tr>
        <tr><td>Design review</td><td>3B</td><td>Iris</td></tr>
        <tr><td>Tue</td><td>Bug bash</td><td>2C</td><td>Sam</td></tr>
    </tbody>
</table>

<h2>D. colspan + rowspan together</h2>
<table>
    <thead>
        <tr><th>Day</th><th>09:00</th><th>10:00</th><th>11:00</th><th>12:00</th></tr>
    </thead>
    <tbody>
        <tr><td>Mon</td><td colspan="2">Standup + triage</td><td>Review</td><td rowspan="2">Deep work</td></tr>
        <tr><td>Tue</td><td>Bash</td><td colspan="2">Pairing</td></tr>
        <tr><td>Wed</td><td colspan="4">Offsite</td></tr>
    </tbody>
</table>

<h2>E. border-collapse: separate + border-spacing</h2>
<table class="separate">
    <thead>
        <tr><th>Key</th><th>Value</th><th>Type</th></tr>
    </thead>
    <tbody>
        <tr><td>renderer</td><td>d3d11</td><td>string</td></tr>
        <tr><td>vsync</td><td>on</td><td>bool</td></tr>
    </tbody>
</table>
)HTML";

int main() {
    affineui::Ui ui;
    ui.html(kHtml);

    sapp_desc desc{};
    desc.width         = 1100;
    desc.height        = 1000;
    desc.window_title  = "AffineUI - table probes";
    desc.high_dpi      = true;
    desc.swap_interval = 1;
    desc.sample_count  = 1;
    desc.logger.func   = slog_func;
    affineui::sokol::wire(desc, ui);
    sapp_run(&desc);
    return 0;
}
