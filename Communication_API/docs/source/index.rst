..
   Fatek SDK Communication SDK Documentation - V1.2.0
   ================================================
   Main index page with inline CSS for guaranteed rendering

.. raw:: html

   <style>
     /* ============================================================
        M-PLC SDK Landing Page - Inline Styles
        Full Width + Dark/Light Mode Support
        ============================================================ */

     /* ---------- CSS Variables for Theme Support ---------- */
     :root {
       --bg-color: #f8fafc;
       --card-bg: #ffffff;
       --text-color: #1e293b;
       --text-secondary: #475569;
       --border-color: #eef2f6;
       --border-hover: #3b82f6;
       --link-color: #2563eb;
       --link-hover: #1d4ed8;
       --badge-bg: #dbeafe;
       --badge-color: #1d4ed8;
       --tag-core-bg: #dbeafe;
       --tag-core-color: #1d4ed8;
       --tag-protocol-bg: #e0e7ff;
       --tag-protocol-color: #3730a3;
       --tag-binding-bg: #fce7f3;
       --tag-binding-color: #be185d;
       --tag-tool-bg: #dcfce7;
       --tag-tool-color: #15803d;
       --path-bg: #f1f5f9;
       --path-color: #334155;
       --path-border: #e2e8f0;
       --path-hover-bg: #dbeafe;
       --path-hover-color: #1d4ed8;
       --path-hover-border: #3b82f6;
       --gradient-start: #0f172a;
       --gradient-end: #3b82f6;
       --footer-text: #94a3b8;
       --footer-link: #64748b;
     }

     /* ---------- Dark Mode (System Preference) ---------- */
     @media (prefers-color-scheme: dark) {
       :root {
         --bg-color: #0f172a;
         --card-bg: #1e293b;
         --text-color: #e2e8f0;
         --text-secondary: #94a3b8;
         --border-color: #334155;
         --border-hover: #60a5fa;
         --link-color: #60a5fa;
         --link-hover: #93bbfc;
         --badge-bg: #1e3a5f;
         --badge-color: #60a5fa;
         --tag-core-bg: #1e3a5f;
         --tag-core-color: #60a5fa;
         --tag-protocol-bg: #1e1b4b;
         --tag-protocol-color: #a5b4fc;
         --tag-binding-bg: #4a1942;
         --tag-binding-color: #f472b6;
         --tag-tool-bg: #14532d;
         --tag-tool-color: #34d399;
         --path-bg: #334155;
         --path-color: #cbd5e1;
         --path-border: #475569;
         --path-hover-bg: #1e3a5f;
         --path-hover-color: #60a5fa;
         --path-hover-border: #60a5fa;
         --gradient-start: #38bdf8;
         --gradient-end: #818cf8;
         --footer-text: #64748b;
         --footer-link: #94a3b8;
       }
     }

     /* ---------- Dark Mode (Manual Toggle - Furo Theme) ---------- */
     body[data-theme="dark"] {
       --bg-color: #0f172a;
       --card-bg: #1e293b;
       --text-color: #e2e8f0;
       --text-secondary: #94a3b8;
       --border-color: #334155;
       --border-hover: #60a5fa;
       --link-color: #60a5fa;
       --link-hover: #93bbfc;
       --badge-bg: #1e3a5f;
       --badge-color: #60a5fa;
       --tag-core-bg: #1e3a5f;
       --tag-core-color: #60a5fa;
       --tag-protocol-bg: #1e1b4b;
       --tag-protocol-color: #a5b4fc;
       --tag-binding-bg: #4a1942;
       --tag-binding-color: #f472b6;
       --tag-tool-bg: #14532d;
       --tag-tool-color: #34d399;
       --path-bg: #334155;
       --path-color: #cbd5e1;
       --path-border: #475569;
       --path-hover-bg: #1e3a5f;
       --path-hover-color: #60a5fa;
       --path-hover-border: #60a5fa;
       --gradient-start: #38bdf8;
       --gradient-end: #818cf8;
       --footer-text: #64748b;
       --footer-link: #94a3b8;
     }

     body[data-theme="light"] {
       --bg-color: #f8fafc;
       --card-bg: #ffffff;
       --text-color: #1e293b;
       --text-secondary: #475569;
       --border-color: #eef2f6;
       --border-hover: #3b82f6;
       --link-color: #2563eb;
       --link-hover: #1d4ed8;
       --badge-bg: #dbeafe;
       --badge-color: #1d4ed8;
       --tag-core-bg: #dbeafe;
       --tag-core-color: #1d4ed8;
       --tag-protocol-bg: #e0e7ff;
       --tag-protocol-color: #3730a3;
       --tag-binding-bg: #fce7f3;
       --tag-binding-color: #be185d;
       --tag-tool-bg: #dcfce7;
       --tag-tool-color: #15803d;
       --path-bg: #f1f5f9;
       --path-color: #334155;
       --path-border: #e2e8f0;
       --path-hover-bg: #dbeafe;
       --path-hover-color: #1d4ed8;
       --path-hover-border: #3b82f6;
       --gradient-start: #0f172a;
       --gradient-end: #3b82f6;
       --footer-text: #94a3b8;
       --footer-link: #64748b;
     }

     /* ---------- Landing Container - Full Width ---------- */
     .landing-container {
       max-width: 100% !important;
       width: 100% !important;
       margin: 0 !important;
       padding: 2rem 3rem !important;
       font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto,
           "Helvetica Neue", Arial, sans-serif;
       color: var(--text-color);
       line-height: 1.6;
       background: var(--bg-color);
       min-height: 100vh;
       box-sizing: border-box;
       transition: background 0.3s ease, color 0.3s ease;
     }

     /* ---------- Header ---------- */
     .landing-header {
       text-align: center;
       padding: 3rem 1rem 2rem;
       border-bottom: 1px solid var(--border-color);
       margin-bottom: 2.5rem;
       background: transparent;
       transition: border-color 0.3s ease;
     }

     .landing-header h1 {
       font-size: 2.8rem;
       font-weight: 700;
       letter-spacing: -0.02em;
       background: linear-gradient(135deg, var(--gradient-start), var(--gradient-end));
       -webkit-background-clip: text;
       -webkit-text-fill-color: transparent;
       background-clip: text;
       margin: 0 0 0.5rem 0;
       transition: background 0.3s ease;
     }

     .landing-header .badge {
       display: inline-block;
       background: var(--badge-bg);
       color: var(--badge-color);
       font-size: 0.85rem;
       font-weight: 600;
       padding: 0.25rem 1.2rem;
       border-radius: 20px;
       margin-top: 0.25rem;
       transition: background 0.3s ease, color 0.3s ease;
     }

     .landing-header p {
       margin-top: 0.75rem;
       color: var(--text-secondary);
       font-size: 1.15rem;
       max-width: 800px;
       margin-left: auto;
       margin-right: auto;
       transition: color 0.3s ease;
     }

     /* ---------- Quick Start Grid ---------- */
     .quick-start-grid {
       display: grid;
       grid-template-columns: 1fr 1fr;
       gap: 1.5rem;
       margin-bottom: 3rem;
       max-width: 100%;
     }

     .quick-card {
       background: var(--card-bg);
       border-radius: 16px;
       padding: 2rem 1.8rem;
       box-shadow: 0 4px 12px rgba(0, 0, 0, 0.05);
       border: 1px solid var(--border-color);
       transition: transform 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   box-shadow 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   border-color 0.3s ease,
                   background 0.3s ease;
     }

     .quick-card:hover {
       transform: translateY(-6px);
       box-shadow: 0 16px 40px rgba(0, 0, 0, 0.12);
       border-color: var(--border-hover);
     }

     .quick-card h2 {
       font-size: 1.3rem;
       font-weight: 600;
       margin: 0 0 0.5rem 0;
       color: var(--text-color);
       transition: color 0.3s ease;
     }

     .quick-card p {
       color: var(--text-secondary);
       font-size: 0.95rem;
       margin: 0 0 1rem 0;
       transition: color 0.3s ease;
     }

     .quick-card ul {
       list-style: none;
       padding: 0;
       margin: 0;
     }

     .quick-card ul li {
       margin-bottom: 0.4rem;
       padding: 0.2rem 0;
       border-bottom: 1px solid transparent;
       transition: border-color 0.2s ease;
     }

     .quick-card ul li:hover {
       border-bottom-color: var(--border-hover);
     }

     .quick-card ul li a {
       color: var(--link-color);
       text-decoration: none;
       font-weight: 500;
       font-size: 0.95rem;
       display: inline-flex;
       align-items: center;
       gap: 0.3rem;
       transition: color 0.2s ease, transform 0.2s ease;
     }

     .quick-card ul li a:hover {
       color: var(--link-hover);
       transform: translateX(4px);
       text-decoration: underline;
     }

     .quick-card ul li a .arrow {
       font-size: 0.7rem;
       opacity: 0.5;
       transition: transform 0.2s ease;
     }

     .quick-card ul li a:hover .arrow {
       transform: translateX(6px);
       opacity: 1;
     }

     /* ---------- Module Section ---------- */
     .section-title {
       font-size: 1.6rem;
       font-weight: 600;
       margin: 2.5rem 0 1.2rem;
       color: var(--text-color);
       letter-spacing: -0.01em;
       border-left: 5px solid var(--border-hover);
       padding-left: 1rem;
       transition: color 0.3s ease, border-color 0.3s ease;
     }

     .module-grid {
       display: grid;
       grid-template-columns: repeat(3, 1fr);
       gap: 1.2rem;
       max-width: 100%;
     }

     .module-card {
       background: var(--card-bg);
       border-radius: 12px;
       padding: 1.2rem 1.4rem;
       border: 1px solid var(--border-color);
       transition: transform 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   box-shadow 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   border-color 0.3s ease,
                   background 0.3s ease;
       display: flex;
       flex-direction: column;
       min-height: 160px;
     }

     .module-card:hover {
       background: var(--card-bg);
       border-color: var(--border-hover);
       transform: translateY(-4px);
       box-shadow: 0 8px 28px rgba(59, 130, 246, 0.12);
     }

     .module-card .tag {
       display: inline-block;
       font-size: 0.65rem;
       font-weight: 600;
       text-transform: uppercase;
       letter-spacing: 0.04em;
       padding: 0.15rem 0.7rem;
       border-radius: 12px;
       margin-bottom: 0.4rem;
       transition: background 0.3s ease, color 0.3s ease;
       align-self: flex-start;
     }

     .module-card .tag.core {
       background: var(--tag-core-bg);
       color: var(--tag-core-color);
     }

     .module-card .tag.protocol {
       background: var(--tag-protocol-bg);
       color: var(--tag-protocol-color);
     }

     .module-card .tag.binding {
       background: var(--tag-binding-bg);
       color: var(--tag-binding-color);
     }

     .module-card .tag.tool {
       background: var(--tag-tool-bg);
       color: var(--tag-tool-color);
     }

     .module-card h3 {
       font-size: 1.05rem;
       font-weight: 600;
       margin: 0 0 0.2rem 0;
     }

     .module-card h3 a {
       color: var(--text-color);
       text-decoration: none;
       transition: color 0.2s ease;
     }

     .module-card h3 a:hover {
       color: var(--link-color);
     }

     .module-card p {
       font-size: 0.9rem;
       color: var(--text-secondary);
       margin: 0.3rem 0 0.5rem;
       transition: color 0.3s ease;
       flex: 1;
     }

     /* ---------- Path Span ---------- */
     .module-card .path {
       font-size: 0.75rem;
       color: var(--path-color);
       font-family: "SF Mono", "Fira Code", "Consolas", monospace;
       background: var(--path-bg);
       padding: 0.2rem 0.7rem;
       border-radius: 8px;
       display: inline-block;
       border: 1px solid var(--path-border);
       transition: background 0.25s ease, border-color 0.25s ease,
                   color 0.25s ease;
       align-self: flex-start;
       margin-top: auto;
     }

     .module-card:hover .path {
       background: var(--path-hover-bg);
       border-color: var(--path-hover-border);
       color: var(--path-hover-color);
     }

     /* ---------- Footer ---------- */
     .landing-footer {
       margin-top: 3.5rem;
       padding-top: 1.8rem;
       border-top: 1px solid var(--border-color);
       text-align: center;
       font-size: 0.85rem;
       color: var(--footer-text);
       transition: border-color 0.3s ease, color 0.3s ease;
     }

     .landing-footer a {
       color: var(--footer-link);
       text-decoration: none;
       transition: color 0.2s ease;
     }

     .landing-footer a:hover {
       color: var(--link-color);
       text-decoration: underline;
     }

     .landing-footer .footer-version {
       margin-top: 0.3rem;
       font-size: 0.8rem;
     }

     /* ---------- Responsive ---------- */
     @media (max-width: 1024px) {
       .module-grid {
         grid-template-columns: repeat(2, 1fr);
       }

       .landing-container {
         padding: 1.5rem 2rem !important;
       }
     }

     @media (max-width: 768px) {
       .quick-start-grid {
         grid-template-columns: 1fr;
       }

       .module-grid {
         grid-template-columns: 1fr;
       }

       .landing-header h1 {
         font-size: 2rem;
       }

       .landing-container {
         padding: 1rem !important;
       }

       .landing-header {
         padding: 2rem 0.5rem 1.5rem;
       }

       .module-card {
         min-height: 140px;
       }
     }

     /* ---------- Hide Sphinx Footer Elements ---------- */
     html footer,
    .footer {
      display: none !important;
      visibility: hidden !important;
    }

    footer[role="contentinfo"] {
      display: none !important;
    }

    .related-pages,
    .prev-next {
      display: none !important;
    }
   </style>

   <div class="landing-container">

     <!-- ===== Header ===== -->
     <header class="landing-header">
       <h1>📡 Fatek Communication SDK</h1>
       <div class="badge">Version 1.2.0</div>
       <p>
         Complete Fatek PLC Communication Solution<br />
         <strong>Binary Protocol (M-Series)</strong> &nbsp;+&nbsp; <strong>ASCII Protocol (FBs-Series)</strong><br />
         Supports C, C++, Python, C# with Debug Tool
       </p>
     </header>

     <!-- ===== Quick Start Grid ===== -->
     <div class="quick-start-grid">

       <!-- Getting Started Card -->
       <div class="quick-card">
         <h2>Getting Started</h2>
         <p>For application engineers — quick start, connection setup, and API reference examples</p>
         <ul>
           <li><a href="user_manual/User_Manual.html">User Manual <span class="arrow">→</span></a></li>
           <li><a href="mainpage.html">SDK Overview <span class="arrow">→</span></a></li>
           <li><a href="installed_folder_structure.html">Folder Structure <span class="arrow">→</span></a></li>
           <li><a href="DEBUG_TOOL.html">GUI Debug Tool <span class="arrow">→</span></a></li>
           <li><a href="SERIAL_COMMUNICATION.html">Serial Communication <span class="arrow">→</span></a></li>
           <li><a href="USB_COMMUNICATION.html">USB Communication <span class="arrow">→</span></a></li>
         </ul>
       </div>

       <!-- Advanced Development Card -->
       <div class="quick-card">
         <h2>Advanced Development</h2>
         <p>For SDK maintainers and deep integrators — design specs, tests, and module builds</p>
         <ul>
           <li><a href="API_DESIGN.html">API Design Specification <span class="arrow">→</span></a></li>
           <li><a href="CLIENT_LIB_TEST.html">Client Library Tests <span class="arrow">→</span></a></li>
           <li><a href="CPP_WRAPPER_TEST.html">C++ Wrapper Tests <span class="arrow">→</span></a></li>
           <li><a href="MULTI_LANGUAGE_TEST.html">Multi-Language Tests <span class="arrow">→</span></a></li>

         </ul>
       </div>

     </div>

     <!-- ===== Binary Protocol Modules ===== -->
     <h2 class="section-title">📦 Binary Protocol — M-Series</h2>

     <div class="module-grid">

       <!-- Packet Maker -->
       <div class="module-card">
         <span class="tag protocol">Protocol</span>
         <h3><a href="packet_maker/packet_maker.html">Packet Maker</a></h3>
         <p>CRC16-Modbus, protocol frame builder/parser, and address string parser for M-Series PLCs</p>
         <span class="path">📁 packet_maker/</span>
       </div>
     </div>

     <!-- ===== ASCII Protocol Modules ===== -->
     <h2 class="section-title">📦 ASCII Protocol — FBs-Series</h2>

     <div class="module-grid">

       <!-- ASCII Protocol Landing -->
       <div class="module-card">
         <span class="tag protocol">Protocol</span>
         <h3><a href="ascii_protocol/ascii_protocol.html">ASCII Protocol</a></h3>
         <p>Complete FATEK ASCII text protocol library for FBs-Series PLCs (landing page)</p>
         <span class="path">📁 ascii_protocol/</span>
       </div>
     </div>

     <!-- ===== Core Client & Wrappers ===== -->
     <h2 class="section-title">📦 Client Libraries & Bindings</h2>

     <div class="module-grid">

       <!-- Client Library -->
       <div class="module-card">
         <span class="tag core">Core</span>
         <h3><a href="client_lib/client_lib.html">Client Library</a></h3>
         <p>Protocol-aware C API — connection management, read/write, batch, random access, protocol dispatch</p>
         <span class="path">📁 client_lib/</span>
       </div>

       <!-- C++ Wrapper -->
       <div class="module-card">
         <span class="tag core">Core</span>
         <h3><a href="cpp_wrapper/MPlcClient.html">C++ Wrapper</a></h3>
         <p>RAII, type safety, lambda callbacks, subscription mechanisms, runtime protocol selection (COMBINED)</p>
         <span class="path">📁 cpp_wrapper/</span>
       </div>

       <!-- Python Bindings -->
       <div class="module-card">
         <span class="tag binding">Binding</span>
         <h3><a href="python_binding/mplc_bindings.html">Python Bindings</a></h3>
         <p>mplc module via pybind11 with type-safe operations and runtime protocol selection</p>
         <span class="path">📁 library_bindings/python</span>
       </div>

       <!-- C# Bindings -->
       <div class="module-card">
         <span class="tag binding">Binding</span>
         <h3><a href="csharp_binding/csharp_MPlcClient.html">C# Bindings</a></h3>
         <p>P/Invoke wrapper with MPlcClient class, IDisposable pattern, and full examples</p>
         <span class="path">📁 library_bindings/csharp</span>
       </div>

     </div>

     <!-- ===== Tools ===== -->
     <h2 class="section-title">🛠️ Tools & References</h2>

     <div class="module-grid">

       <!-- GUI Debug Tool -->
       <div class="module-card">
         <span class="tag tool">Tool</span>
         <h3><a href="DEBUG_TOOL.html">GUI Debug Tool</a></h3>
         <p>Qt-based application with 7 tabs for all SDK functionality (auto-detects binary/ASCII at DLL load)</p>
         <span class="path">📁 M_PLC_Debug_tools/</span>
       </div>

       <!-- DLL Exports -->
       <div class="module-card">
         <span class="tag tool">Reference</span>
         <h3><a href="DLL_EXPORTS.html">DLL Exports Reference</a></h3>
         <p>Complete list of exported functions from client_lib.dll, packet_maker.dll, and ascii_protocol.dll</p>
         <span class="path">📁 BIN</span>
       </div>

       <!-- API Design -->
       <div class="module-card">
         <span class="tag core">Spec</span>
         <h3><a href="API_DESIGN.html">API Design</a></h3>
         <p>Complete API specification, design principles, and implementation status</p>
         <span class="path">📁 API_DESIGN</span>
       </div>

     </div>

     <!-- ===== Footer ===== -->
     <footer class="landing-footer">
       <p>
         © 2026 Fatek Automation Corp. &nbsp;·&nbsp;
         <a href="https://www.fatek.com/en" target="_blank">fatek.com</a>
       </p>
       <p class="footer-version">
         Version 1.2.0 · Last Updated 2026-09-04
       </p>
     </footer>

   </div>

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: 1. User Manual

   user_manual/User_Manual
   user_manual/index

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: 2. Main Page & Setup

   mainpage
   installed_folder_structure

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: 3. Binary Protocol (M-Series)

   API_DESIGN
   client_lib/index
   cpp_wrapper/MPlcClient
   packet_maker/index

.. toctree::
   :hidden:
   :maxdepth: 2
   :caption: 4. ASCII Protocol (FBs-Series)

   ascii_protocol/ascii_protocol
   ascii_protocol/index

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: 5. Language Bindings

   python_binding/mplc_bindings
   csharp_binding/csharp_MPlcClient

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: 6. Reference & Tools

   CLIENT_LIB_TEST
   CPP_WRAPPER_TEST
   MULTI_LANGUAGE_TEST
   DEBUG_TOOL
   SERIAL_COMMUNICATION
   USB_COMMUNICATION
   DLL_EXPORTS