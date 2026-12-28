# CPEX Rollback


Rollback netcode para **BlazBlue: Chronophantasma Extend** (Steam), con [GGPO](https://github.com/pond3r/ggpo).

> **Versión beta (v0.9.4).** Funciona en peleas reales entre dos PC, pero falta probar personajes y conexiones con ping alto.

## Qué hace

- Rollback en las partidas en línea del propio juego, a través de Steam.
- Se activa solo cuando los dos jugadores tienen el mod.
- Muestra el ping y los frames de rollback encima del tiempo restante.
- Compara la pelea de los dos PC mientras juegan y avisa si dejan de coincidir.
- Si el rival no tiene el mod, se juega con la red normal del juego.
- Espectadores (experimental): ven la pelea con unos dos segundos de retraso. También necesitan el mod.

## Instalar

Descarga el zip de la última versión en [Releases](https://github.com/VanarTechlab/bbcpex-rollback/releases) y descomprímelo.

1. Cierra el juego.
2. En Steam: clic derecho en el juego > **Administrar** > **Ver archivos locales**.
3. Copia `dinput8.dll` en esa carpeta, junto a `BBCPEX.exe`. Si ya tenías otra versión, reemplázala.
4. Tu rival tiene que hacer lo mismo.

Para quitarlo, borra `dinput8.dll` y los archivos `cpex-rollback*.log`.

## Jugar

1. Entrar en una sala privada.
2. Empezar la pelea. El rollback se activa unos segundos después.
3. Encima del tiempo restante verás el ping en milisegundos y los frames de rollback, el mayor del último segundo.

En modo ventana, el título también dice `ROLLBACK ACTIVO` y si la pelea está sincronizada.

## Estado

**Probado entre dos PC:** 51 peleas completas, con unos 30 ms de ping y un máximo de 7 frames de rollback. En las 26 más recientes, con las versiones 0.9.2 a 0.9.4, no hubo ninguna desincronización.

| Personajes | Estado |
|---|---|
| Azrael, Celica, Hakumen, Jin, Litchi, Noel, Platinum, Rachel, Ragna, Tager, Terumi, Tsubaki, Valkenhayn | Probados entre dos PC |
| Amane, Arakune, Carl, Hazama, Mu, Nu, Relius | Probados solo contra un rival simulado |
| Bang, Bullet, Izayoi, Kagura, Kokonoe, Lambda, Makoto, Taokaka | Sin probar |

**Limitaciones:**

- Los espectadores son experimentales. En las pruebas reales vieron la misma pelea que los jugadores. Al comenzar la pelea, la imagen se les detiene unos 2 segundos: es normal. Tienen que estar en la sala antes de que empiece la pelea.
- No está probado con ping alto en partidas reales.
- Solo funciona con la versión de Steam para la que se hizo. Con otro ejecutable no instala nada.
- Los dos jugadores deben usar la misma versión. Con la v0.9, el aviso `DESINCRONIZADO` podía salir por error.

## Si algo falla

Abre un *issue* con los personajes, el ping, lo que viste y el archivo `cpex-rollback.log` de los **dos** PC. Está en la carpeta del juego. Contiene datos de rendimiento y de la conexión; revísalo antes de publicarlo.

## Compilar

En Linux o WSL:

```bash
sudo apt install g++-mingw-w64-i686
bash compilar.sh
```

El resultado es `dinput8.dll`, en la misma carpeta.

## El código

| Archivo en `src/` | Qué contiene |
|---|---|
| `main.cpp` | Carga como `dinput8.dll` e instalación de los enganches |
| `base.h` | Registro, lectura de memoria y utilidades |
| `direcciones.h` | Direcciones de `BBCPEX.exe` |
| `estado.h` | Qué memoria forma la pelea; guardarla y cargarla |
| `juego.h` | Consultas al juego: partida en línea, rival y mandos |
| `simulacion.h` | Avanzar la pelea o rehacer un frame sin dibujarlo |
| `sonido.h` | Que un rollback no repita sonidos |
| `firma.h` | Resumen de la pelea para compararla entre los dos PC |
| `red.h` | Mensajes con el mod del rival por Steam |
| `rollback.h` | La sesión de GGPO |
| `pantalla.h` | Texto encima del reloj |
| `espectador.h` | Enviar la pelea a quien mira y reproducirla en su PC |

`ggpo/` es GGPO con cambios pequeños, entre ellos poder enviar por Steam en vez de por UDP.

## Agradecimientos

Gracias a **[ENVYFGC](https://github.com/ENVYFGC)**, autor de [bbcse-rollback](https://github.com/ENVYFGC/bbcse-rollback), el rollback de BlazBlue: Continuum Shift Extend. Su trabajo, publicado como código libre, inspiró este proyecto y sirvió de base para su planteamiento en línea. Si juegas a Continuum Shift Extend, prueba su mod.

## Créditos

- **ENVYFGC**: bbcse-rollback (GPL-3.0), base del planteamiento en línea.
- **GGPO**: Tony Cannon, GroundStorm Studios.
- **Vanar**: proyecto y pruebas.

## Licencia

GPL-3.0 (`LICENSE`). GGPO tiene licencia MIT (`ggpo/LICENSE`).

Proyecto de fans, sin relación con Arc System Works. No incluye archivos del juego: necesitas tu propia copia de Steam.
