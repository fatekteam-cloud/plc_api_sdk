..
   M-PLC Communication SDK Documentation - V1.0.7
   ================================================
   Main index page with inline CSS for guaranteed rendering

.. raw:: html

   <style>

     /* ---------- Landing Container ---------- */
     .landing-container {
       max-width: 1200px;
       margin: 0 auto;
       padding: 2rem 1.5rem;
       font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto,
           "Helvetica Neue", Arial, sans-serif;
       color: #1e293b;
       line-height: 1.6;
       background: #f8fafc;
       min-height: 100vh;
     }

     /* ---------- Header ---------- */
     .landing-header {
       text-align: center;
       padding: 3rem 1rem 2rem;
       border-bottom: 1px solid #e2e8f0;
       margin-bottom: 2.5rem;
       background: transparent;
     }

     .landing-header h1 {
       font-size: 2.8rem;
       font-weight: 700;
       letter-spacing: -0.02em;
       background: linear-gradient(135deg, #0f172a, #3b82f6);
       -webkit-background-clip: text;
       -webkit-text-fill-color: transparent;
       background-clip: text;
       margin: 0 0 0.5rem 0;
     }

     .landing-header .badge {
       display: inline-block;
       background: #dbeafe;
       color: #1d4ed8;
       font-size: 0.85rem;
       font-weight: 600;
       padding: 0.25rem 1.2rem;
       border-radius: 20px;
       margin-top: 0.25rem;
     }

     .landing-header p {
       margin-top: 0.75rem;
       color: #475569;
       font-size: 1.15rem;
       max-width: 600px;
       margin-left: auto;
       margin-right: auto;
     }

     /* ---------- Quick Start Grid ---------- */
     .quick-start-grid {
       display: grid;
       grid-template-columns: 1fr 1fr;
       gap: 1.5rem;
       margin-bottom: 3rem;
     }

     .quick-card {
       background: #ffffff;
       border-radius: 16px;
       padding: 2rem 1.8rem;
       box-shadow: 0 4px 12px rgba(0, 0, 0, 0.05);
       border: 1px solid #eef2f6;
       transition: transform 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   box-shadow 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   border-color 0.3s ease;
     }

     .quick-card:hover {
       transform: translateY(-6px);
       box-shadow: 0 16px 40px rgba(0, 0, 0, 0.12);
       border-color: #3b82f6;
     }

     .quick-card .icon {
       font-size: 2rem;
       margin-bottom: 0.5rem;
       display: block;
     }

     .quick-card h2 {
       font-size: 1.3rem;
       font-weight: 600;
       margin: 0 0 0.5rem 0;
       color: #0f172a;
     }

     .quick-card p {
       color: #475569;
       font-size: 0.95rem;
       margin: 0 0 1rem 0;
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
       border-bottom-color: #dbeafe;
     }

     .quick-card ul li a {
       color: #2563eb;
       text-decoration: none;
       font-weight: 500;
       font-size: 0.95rem;
       display: inline-flex;
       align-items: center;
       gap: 0.3rem;
       transition: color 0.2s ease, transform 0.2s ease;
     }

     .quick-card ul li a:hover {
       color: #1d4ed8;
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
       color: #0f172a;
       letter-spacing: -0.01em;
       border-left: 5px solid #3b82f6;
       padding-left: 1rem;
     }

     .module-grid {
       display: grid;
       grid-template-columns: repeat(3, 1fr);
       gap: 1.2rem;
     }

     .module-card {
       background: #ffffff;
       border-radius: 12px;
       padding: 1.2rem 1.4rem;
       border: 1px solid #eef2f6;
       transition: transform 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   box-shadow 0.3s cubic-bezier(0.4, 0, 0.2, 1),
                   border-color 0.3s ease,
                   background 0.3s ease;
     }

     .module-card:hover {
       background: #fafcff;
       border-color: #3b82f6;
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
     }

     .module-card .tag.core {
       background: #dbeafe;
       color: #1d4ed8;
     }

     .module-card .tag.binding {
       background: #fce7f3;
       color: #be185d;
     }

     .module-card .tag.tool {
       background: #dcfce7;
       color: #15803d;
     }

     .module-card h3 {
       font-size: 1.05rem;
       font-weight: 600;
       margin: 0 0 0.2rem 0;
     }

     .module-card h3 a {
       color: #0f172a;
       text-decoration: none;
       transition: color 0.2s ease;
     }

     .module-card h3 a:hover {
       color: #2563eb;
     }

     .module-card p {
       font-size: 0.9rem;
       color: #475569;
       margin: 0.3rem 0 0.5rem;
     }

     /* ---------- Path Span ---------- */
     .module-card .path {
       font-size: 0.75rem;
       color: #334155;
       font-family: "SF Mono", "Fira Code", "Consolas", monospace;
       background: #f1f5f9;
       padding: 0.2rem 0.7rem;
       border-radius: 8px;
       display: inline-block;
       border: 1px solid #e2e8f0;
       transition: background 0.25s ease, border-color 0.25s ease, color 0.25s ease;
     }

     .module-card:hover .path {
       background: #dbeafe;
       border-color: #3b82f6;
       color: #1d4ed8;
     }

     /* ---------- Footer ---------- */
     .landing-footer {
       margin-top: 3.5rem;
       padding-top: 1.8rem;
       border-top: 1px solid #e2e8f0;
       text-align: center;
       font-size: 0.85rem;
       color: #94a3b8;
     }

     .landing-footer a {
       color: #64748b;
       text-decoration: none;
       transition: color 0.2s ease;
     }

     .landing-footer a:hover {
       color: #2563eb;
       text-decoration: underline;
     }

     /* ---------- Responsive ---------- */
     @media (max-width: 1024px) {
       .module-grid {
         grid-template-columns: repeat(2, 1fr);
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
         padding: 1rem 0.8rem;
       }

       .landing-header {
         padding: 2rem 0.5rem 1.5rem;
       }
     }
   </style>

   <div class="landing-container">

     <!-- ===== Header ===== -->
     <header class="landing-header">
       <h1> M-PLC Communication SDK  V1.0.7</h1>
       <div class="badge">Version 1.0.7</div>
     </header>

     <!-- ===== Quick Start Grid ===== -->
     <div class="quick-start-grid">

       <!-- Getting Started Card -->
       <div class="quick-card">
         <h2>Getting Started</h2>
         <p>For application engineers — quick start, connection setup, and API reference examples</p>
         <ul>
           <li><a href="User_Manual.html">User Manual <span class="arrow">→</span></a></li>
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
         <p>Design specs, tests, and module builds</p>
         <ul>
           <li><a href="API_DESIGN.html">API Design Specification <span class="arrow">→</span></a></li>
           <li><a href="CLIENT_LIB_TEST.html">Client Library Tests <span class="arrow">→</span></a></li>
           <li><a href="CPP_WRAPPER_TEST.html">C++ Wrapper Tests <span class="arrow">→</span></a></li>
           <li><a href="MULTI_LANGUAGE_TEST.html">Multi-Language Tests <span class="arrow">→</span></a></li>
         </ul>
       </div>

     </div>

     <!-- ===== Module Overview ===== -->
     <h2 class="section-title">📦 Module Overview</h2>

     <div class="module-grid">

       <!-- Packet Maker -->
       <div class="module-card">
         <span class="tag core">Core</span>
         <h3><a href="packet_maker/packet_maker.html">Packet Maker</a></h3>
         <p>CRC calculation, protocol frame builder/parser, and address string parser</p>
         <span class="path">📁 packet_maker/</span>
       </div>

       <!-- Client Library -->
       <div class="module-card">
         <span class="tag core">Core</span>
         <h3><a href="client_lib/client_lib.html">Client Library</a></h3>
         <p>C API with connection management, read/write, batch, and random access</p>
         <span class="path">📁 client_lib/</span>
       </div>

       <!-- C++ Wrapper -->
       <div class="module-card">
         <span class="tag core">Core</span>
         <h3><a href="cpp_wrapper/MPlcClient.html">C++ Wrapper</a></h3>
         <p>RAII, type safety, lambda callbacks, and subscription mechanisms</p>
         <span class="path">📁 cpp_wrapper/</span>
       </div>

       <!-- Python Bindings -->
       <div class="module-card">
         <span class="tag binding">Binding</span>
         <h3><a href="python_binding/mplc_bindings.html">Python Bindings</a></h3>
         <p>mplc module via pybind11 with type-safe operations</p>
         <span class="path">📁 library_bindings/python</span>
       </div>

       <!-- C# Bindings -->
       <div class="module-card">
         <span class="tag binding">Binding</span>
         <h3><a href="csharp_binding/csharp_MPlcClient.html">C# Bindings</a></h3>
         <p>P/Invoke wrapper with MPlcClient class and full examples</p>
         <span class="path">📁 library_bindings/csharp</span>
       </div>

       <!-- GUI Debug Tool -->
       <div class="module-card">
         <span class="tag tool">Tool</span>
         <h3><a href="DEBUG_TOOL.html">Debug Tool</a></h3>
         <p>Qt-based application with 7 tabs for all SDK functionality</p>
         <span class="path">📁 MPLC_Debug_tools/</span>
       </div>

     </div>

     <!-- ===== Footer ===== -->
     <footer class="landing-footer">
       <p>
         © 2026 Fatek Automation Corp. &nbsp;·&nbsp;
         <a href="https://fatek.com" target="_blank">fatek.com</a> &nbsp;·&nbsp;
         <a href="mailto:support@fatek.com">support@fatek.com</a>
       </p>
       <p style="margin-top: 0.3rem; font-size: 0.8rem;">
         Version 1.0.7 · Last Updated 2026-07-14
       </p>
     </footer>

   </div>

.. toctree::
   :hidden:

   User_Manual
   mainpage
   installed_folder_structure
   API_DESIGN
   CLIENT_LIB_TEST
   CPP_WRAPPER_TEST
   MULTI_LANGUAGE_TEST
   DEBUG_TOOL
   SERIAL_COMMUNICATION
   USB_COMMUNICATION
   packet_maker/packet_maker
   packet_maker/fatek_crc
   packet_maker/fatek_protocol
   packet_maker/address_parser
   client_lib/client_lib
   client_lib/plc_client
   client_lib/serial_transport
   client_lib/tcp_transport
   cpp_wrapper/MPlcClient
   python_binding/mplc_bindings
   csharp_binding/csharp_MPlcClient