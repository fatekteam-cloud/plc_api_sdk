**M-PLC Communication SDK Documentation** - **V1.0.4**

Welcome to the M-PLC Communication SDK documentation. This SDK provides a complete solution for communicating with Fatek M-Series PLCs.

For starting read the **User Manual** and check the **Getting Started** section for installation and basic usage instructions. 

For detailed information on the API design, tests, and module implementations, refer to the respective sections below.

.. toctree::
   :maxdepth: 2
   :caption: Getting Started

   User_Manual
   mainpage
   installed_folder_structure

.. toctree::
   :maxdepth: 2
   :caption: API Design & Tests

   API_DESIGN
   CLIENT_LIB_TEST
   CPP_WRAPPER_TEST
   MULTI_LANGUAGE_TEST
   DEBUG_TOOL
   SERIAL_COMMUNICATION
   USB_COMMUNICATION

.. toctree::
   :maxdepth: 2
   :caption: Packet Maker Module

   packet_maker/packet_maker
   packet_maker/fatek_crc
   packet_maker/fatek_protocol
   packet_maker/address_parser

.. toctree::
   :maxdepth: 2
   :caption: Client Library Module

   client_lib/client_lib
   client_lib/plc_client
   client_lib/serial_transport
   client_lib/tcp_transport

.. toctree::
   :maxdepth: 2
   :caption: C++ Wrapper Module

   cpp_wrapper/MPlcClient

.. toctree::
   :maxdepth: 2
   :caption: Python Bindings Module

   python_binding/mplc_bindings

.. toctree::
   :maxdepth: 2
   :caption: C# Bindings Module

   csharp_binding/csharp_MPlcClient
