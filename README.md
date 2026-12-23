# CPEX Rollback


Rollback netcode para **BlazBlue: Chronophantasma Extend** (Steam), con [GGPO](https://github.com/pond3r/ggpo).

> **Versión de prueba (v4.0).** Funciona en peleas reales entre dos PC, pero falta probar personajes y conexiones con ping alto.

## Qué hace

- Rollback en las partidas en línea del propio juego, a través de Steam.
- Se activa solo cuando los dos jugadores tienen el mod.
- Muestra el ping y los frames de rollback debajo del tiempo restante.
- Compara la pelea de los dos PC mientras juegan y avisa si dejan de coincidir.
- Si el rival no tiene el mod, se juega con la red normal del juego.

## Instalar

1. Cierra el juego.
2. En Steam: clic derecho en el juego > **Administrar** > **Ver archivos locales**.
3. Copia `dinput8.dll` en esa carpeta, junto a `BBCPEX.exe`. Si ya tenías otra versión, reemplázala.
4. Tu rival tiene que hacer lo mismo.

Para quitarlo, borra `dinput8.dll` y `cpex-rollback.log`.

## Jugar

1. Entrar en una sala privada, solo dos y sin espectadores.
2. Empezar la pelea. El rollback se activa unos segundos después.
3. Debajo del tiempo restante verás el ping en milisegundos y los frames de rollback, el mayor del último segundo.

En modo ventana, el título también dice `ROLLBACK ACTIVO` y si la pelea está sincronizada.

## Estado

**Probado entre dos PC:** 10 peleas completas con las versiones 3.0 a 3.4, con unos 30 ms de ping y un máximo de 3 frames de rollback. La 4.0 ordena el código de la 3.5.2 y conserva su rollback. Las versiones 3.5 y posteriores solo se han probado en el simulador.

| Personajes | Estado |
|---|---|
| Azrael, Celica, Hakumen, Jin, Litchi, Noel, Platinum, Rachel, Ragna, Tager, Terumi, Tsubaki, Valkenhayn | Probados entre dos PC |
| Amane, Arakune, Carl, Hazama, Mu, Nu, Relius | Probados solo contra un rival simulado |
| Bang, Bullet, Izayoi, Kagura, Kokonoe, Lambda, Makoto, Taokaka | Sin probar |

**Limitaciones:**

- No admite espectadores.
- No está probado con ping alto en partidas reales.
- Solo funciona con la versión de Steam para la que se hizo. Con otro ejecutable no instala nada.
- El aviso `DESINCRONIZADO` ha dado falsas alarmas. La 3.5 cambió la comprobación para evitarlas.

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
| `pantalla.h` | Texto debajo del reloj |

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
