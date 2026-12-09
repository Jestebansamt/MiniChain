# MiniChain

Blockchain minimalista con fines educativos, en C++20: hash SHA-256 encadenado, Proof of Work,
wallets ECDSA, transacciones firmadas, saldos por cuenta y una simulación de red con 3 nodos.
Un visor web reproduce, paso a paso, todo lo que ocurre durante la demo.

---

## Resumen rápido

Desde PowerShell, en la carpeta del proyecto:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1   # 1. compila y corre los 3 tests
.\build\minichain.exe                                  # 2. corre la demo (unos segundos)
start .\viewer\index.html                              # 3. abre el visor
```

Si es la primera vez en este computador, antes haz el paso de **Requisitos**.

---

## 1. Requisitos (Windows, una sola vez)

Necesitas **MSYS2** con el entorno **UCRT64**. Si ya lo tienes en `C:\msys64`, pasa al paso 2.

1. Descarga e instala MSYS2 desde <https://www.msys2.org> (deja la ruta por defecto, `C:\msys64`).
2. Abre la terminal **"MSYS2 UCRT64"** desde el menú Inicio y ejecuta:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
                      mingw-w64-ucrt-x86_64-cmake \
                      mingw-w64-ucrt-x86_64-ninja \
                      mingw-w64-ucrt-x86_64-openssl \
                      mingw-w64-ucrt-x86_64-gtest
   ```

Eso instala el compilador (g++), CMake, Ninja, OpenSSL 3 y GoogleTest.

## 2. Compilar y correr los tests

Abre **PowerShell** en la carpeta del proyecto y ejecuta:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Al final debe aparecer:

```
100% tests passed, 0 tests failed out of 3
```

Los 3 tests son los de la demo:

| test | qué demuestra |
|---|---|
| `Chain.ModificarUnBloqueViejoInvalidaLaCadena` | cambiar un bloque antiguo invalida la cadena |
| `Transaction.FirmaAlteradaEsRechazada` | una firma alterada se rechaza |
| `AccountState.NonceRepetidoOSaldoInsuficienteEsRechazado` | no se puede repetir una tx ni gastar lo que no se tiene |

## 3. Correr la demo

```powershell
.\build\minichain.exe
```

La consola narra el escenario completo:

1. Se crean 6 wallets (Alice, Bob, Carol y un minero por nodo).
2. El bloque génesis da 100 a Alice y 50 a Bob. Arrancan 3 nodos.
3. `nodo-A` acepta dos pagos y **rechaza** tres intentos: repetir una tx (nonce), cambiar el destinatario (firma) y gastar de más (saldo).
4. `nodo-A`, `nodo-B` y `nodo-C` minan un bloque cada uno y lo difunden; los demás lo validan y lo aceptan.
5. **El ataque:** `nodo-C` cambia un pago viejo de 30 a 90, re-mina el bloque e intenta colarlo. Su propia cadena queda inválida en cadena (efecto dominó) y `nodo-A` y `nodo-B` lo rechazan por **firma inválida**.

Genera dos archivos:

- `events.jsonl`: el registro de eventos (formato en [docs/events.md](docs/events.md)).
- `viewer/events.js`: los mismos eventos, preparados para el visor.

Opciones:

```powershell
.\build\minichain.exe --bits 20     # minería más rápida (por defecto 22 bits en cero)
.\build\minichain.exe --help
```

No hace falta tocar el PATH: la compilación copia las DLL necesarias junto al `.exe`.

## 4. Abrir el visor

Doble clic en `viewer/index.html` (o `start .\viewer\index.html`). No necesita servidor.

| tecla | acción |
|---|---|
| espacio | reproducir / pausar |
| → / ← | evento siguiente / anterior |
| R | volver al inicio |

- Botones **0.5× · 1× · 2× · 4×** para la velocidad; la barra superior permite saltar a cualquier punto.
- Clic en un evento del registro para ir a él; clic en un nodo para ver los saldos **según ese nodo**.
- `index.html#138` abre directamente en el evento 138 (útil para preparar la exposición).

Escenas:

- **Huella de hash:** cada hash es una franja de colores (un color por byte). Cambiar un dato cambia toda la franja.
- **Minería:** el hash va cambiando; los bits iniciales en cero se marcan frente a la zona exigida.
- **Red:** cada nodo con su propia cadena; los bloques viajan entre nodos al difundirse.
- **Ataque:** al manipular un bloque viejo, la invalidez cae bloque a bloque (efecto dominó).

> Si vuelves a correr la demo, recarga el visor (F5) para ver los nuevos eventos.

---

## Problemas frecuentes

| síntoma | solución |
|---|---|
| `cmake no se reconoce como comando` | Falta el paso 1, o MSYS2 no está en `C:\msys64` (cambia la ruta en `build.ps1`). |
| `la ejecución de scripts está deshabilitada` | Usa el comando tal cual, con `-ExecutionPolicy Bypass`. |
| Falta una DLL al ejecutar | Vuelve a correr `build.ps1`; copia las DLL a `build\`. |
| El visor dice "No hay eventos cargados" | Corre `.\build\minichain.exe` **desde la raíz del proyecto** y recarga la página. |
| Algo raro tras mover la carpeta o cambiar de compilador | Borra `build\` y vuelve a correr `build.ps1`. |

## Estructura

```
src/domain/          reglas de la blockchain: Block, Chain, Transaction, Wallet, AccountState,
                     Proof of Work y los puertos Hasher, Signer, EventSink (sin OpenSSL ni E/S)
src/application/     Node (validar, aceptar o rechazar bloques) y Network (difusión)
src/infrastructure/  OpenSSL: SHA-256 y ECDSA secp256k1; escritor JSONL de eventos
src/presentation/    guion de la demo y narración en consola
tests/               los 3 tests de la demo
viewer/              visor web estático (HTML + CSS + JS, sin dependencias)
docs/events.md       formato del registro de eventos
```

Regla de dependencias: todo apunta al dominio. Solo `infrastructure/` enlaza OpenSSL, y el build lo hace cumplir.
