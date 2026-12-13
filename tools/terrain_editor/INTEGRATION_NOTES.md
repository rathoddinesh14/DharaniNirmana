# Integration notes

## Native viewport embedding

Raven's native viewport API returns an X11 child-window handle. Vishwakarma's
native-window API reparents its GLFW window into Raven's child, allowing the
existing OpenGL device to render there. The repository pins Vishwakarma
revision `3614384d1d7594392798eb384ccc12c56922f0ac`, which includes this API;
no local patch is needed. The integration currently supports Linux/X11 only.

## Ownership and frame order

1. Raven creates its main window and viewport child.
2. Vishwakarma creates an undecorated GLFW window/context.
3. The GLFW X11 window is reparented into Raven's child XID.
4. `createDevice()` binds Vishwakarma to the GLFW context.
5. Raven's frame callback updates viewport dimensions, submits the current
   terrain stream through Vishwakarma, and swaps the child window buffers.
6. Shutdown destroys `IDevice`, then Vishwakarma `Window`, then Raven.

## Threading

Raven UI calls and GLFW/Vishwakarma window operations are performed on the
main/UI thread. Generation is currently synchronous. Do not move `Window`,
`IDevice`, or Raven widget calls to a worker thread.
