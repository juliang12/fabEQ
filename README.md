# FabEQ

**Ecualizador paramétrico gratuito con analizador de espectro en tiempo real**

> Formato: VST3 · Sistema: Windows 10/11 · Precio: Gratis

---

## Características

- **8 bandas paramétricas** independientes, cada una con su propio color
- **Analizador de espectro FFT** en tiempo real que refleja la señal post-EQ
- **Curva EQ interactiva** — arrastrá los nodos con el mouse
- **8 tipos de filtro** por banda: Peak, Low Shelf, High Shelf, Low Pass, High Pass, Notch, Band Pass, All Pass
- **Tooltip al hover** — muestra frecuencia, ganancia y Q al pasar el mouse sobre un nodo
- **Curvas individuales por banda** con color propio
- **Bypass global** — botón ON/OFF para comparar con/sin EQ
- Compatible con **Cubase, Ableton Live, FL Studio, Reaper, Bitwig** y cualquier DAW con soporte VST3
- Preset save/load automático por el DAW

---

## Instalación

### Paso 1 — Descargar

Descargá el archivo `FabEQ-v1.0-Windows.zip` desde la sección **Releases**.

### Paso 2 — Copiar el plugin

Descomprimí el ZIP y copiá la carpeta `FabEQ.vst3` a una de estas rutas:

| Opción | Ruta |
|--------|------|
| **Todos los usuarios** (recomendado) | `C:\Program Files\Common Files\VST3\` |
| **Solo tu usuario** | `C:\Users\TuNombre\AppData\Roaming\VST3\` |

> Para copiar a `Program Files` necesitás permisos de administrador.
> Hacé clic derecho en PowerShell → *Ejecutar como administrador*, luego:
> ```powershell
> Copy-Item "FabEQ.vst3" "C:\Program Files\Common Files\VST3\" -Recurse -Force
> ```

### Paso 3 — Rescanear en tu DAW

| DAW | Dónde rescanear |
|-----|----------------|
| **Cubase** | Studio → VST Plugin Manager → Rescan |
| **Ableton Live** | Preferences → Plug-Ins → Rescan |
| **FL Studio** | Options → Manage plugins → Find more plugins |
| **Reaper** | Options → Preferences → Plug-ins → VST → Re-scan |

---

## Cómo usar FabEQ

| Acción | Resultado |
|--------|-----------|
| **Arrastrar un nodo** | Mueve la frecuencia (eje X) y la ganancia (eje Y) |
| **Rueda del mouse sobre un nodo** | Ajusta el Q (ancho de banda) |
| **Doble click en un nodo** | Activa o desactiva esa banda |
| **Hover sobre un nodo** | Muestra tooltip con frecuencia, ganancia y Q |
| **Botón numérico (1–8)** | Toggle rápido de cada banda |
| **ComboBox de tipo** | Cambia el tipo de filtro de esa banda |
| **Knob Q** | Ajusta el Q con precisión desde el panel inferior |
| **Botón BYPASS** | Desactiva todo el EQ para comparar la señal original |

---

## Requisitos del sistema

- Windows 10 / 11 (64-bit)
- DAW con soporte **VST3**
- No requiere instalador ni drivers adicionales

---

## Licencia

FabEQ es **software libre y gratuito**.  
Podés usarlo en proyectos personales y comerciales sin restricciones.  
Distribuido bajo licencia [GPL v3](https://www.gnu.org/licenses/gpl-3.0.html).  
Construido con [JUCE Framework](https://juce.com).

---

## Compilar desde el código fuente

Si querés compilarlo vos mismo necesitás: **JUCE** (en `C:/JUCE`), **CMake** y **Visual Studio** con soporte C++.

```powershell
# Configurar
cmake -B build -G "Visual Studio 18 2026" -A x64

# Compilar
cmake --build build --config Release
```

El VST3 queda en `build\FabEQ_artefacts\Release\VST3\FabEQ.vst3`.
