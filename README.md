# BloodImGui 0.1.0

Biblioteca experimental de interfaz en modo inmediato para Windows x64.
El contexto y la demo están escritos en Blood. Un backend C conecta la ventana,
los eventos y el dibujo con Win32/GDI. No requiere Dear ImGui ni C++.

## Ejecutar

Desde la raíz del proyecto en PowerShell:

```powershell
.\BloodImGui.exe
```

La tarjeta cambia de coral a verde al pulsar Espacio o al presionar y soltar
el botón izquierdo dentro del control. Soltar fuera cancela el clic.
Redimensiona la ventana para comprobar el centrado. Esc cierra la demo.

## Compilar y probar

Se usaron Blood 0.0.28, LLVM 19.1.7 (clang y lld-link), MSVC Build Tools
y Windows SDK x64. Para otra máquina instala [Blood](https://blood-lang.org/)
y LLVM en PATH, y la carga de trabajo de escritorio C++ de Visual Studio.
Si usas las herramientas locales de este directorio, activa primero:

```powershell
$env:Path = "$PWD\.tools\blood\bin;$PWD\.tools\bin;$env:Path"
```

Con la demo cerrada:

```powershell
blood check
blood test
blood build -o BloodImGui.exe
.\smoke.ps1
```

La última prueba requiere escritorio interactivo y la ventana visible y con foco.
Abre su propia instancia, envía mensajes Win32 y comprueba el color de la franja
al inicio, tras Espacio, al redimensionar y tras el clic. También verifica la salida con Esc.

## Cómo funciona

- `context.blood`: crea un contexto con `context()` y consérvalo entre cuadros.
  Llama a `begin_frame` con posición, botón y foco. Usa `hit` para probar el
  rectángulo (derecha e inferior excluidas) e `interact` una vez por ID positivo
  y estable. El primer control pulsado conserva la captura hasta soltar.
  Termina con `end_frame`. Perder el foco cancela la interacción.
- `main.blood`: contrato FFI de Window y ejemplo de composición. La aplicación
  conserva el estado de la señal y vuelve a declarar los elementos en cada cuadro.
- `win32.c`: espera eventos sin sondeo continuo, mantiene un bitmap de respaldo
  y presenta con BitBlt. Las coordenadas son píxeles del área cliente.

Alcance actual: una ventana, texto ASCII y rectángulos sólidos. Sin backend
GPU, widgets empaquetados ni compatibilidad directa con la API de Dear ImGui.

Historial: [CHANGELOG.md](CHANGELOG.md).
