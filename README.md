# Pagger Sniffer

Aplicación para **Flipper Zero** que escucha, decodifica y genera ficheros `.sub`
para buscapersonas de restaurante **Retekess** directamente desde el propio
Flipper, sin depender de una web externa.

A diferencia de los generadores web clásicos (que te obligan a copiar a mano el
*hex key* capturado), esta app hace todo el ciclo en el dispositivo: pones el
radio a escuchar, va **acumulando todas las capturas** que detecta (no solo la
última) y, desde la lista, generas el `.sub` del buscapersonas que quieras.

> **Aviso.** Hecha para investigación y para probar **tu propio equipo** Retekess.
> Activar, silenciar o desemparejar buscapersonas de un local ajeno interfiere
> con su servicio y puede ser ilegal. Úsala de forma responsable.

## Modelos soportados

| Modelo            | Protocolo | Frecuencia   | Bits | TE  | Notas                        |
|-------------------|-----------|--------------|------|-----|------------------------------|
| Retekess T119 / TD165 | Princeton | 433.92 MHz   | 24   | 271 | Acción: Ring / Mute          |
| Retekess TD157    | Princeton | 433.92 MHz   | 24   | 212 | Acción de llamada fija       |
| Retekess TD174    | SMC5326   | 433.889 MHz  | 25   | 326 | Opción *Desync* en vez de *Turn-off* |

La codificación está portada 1:1 de los generadores web de
[Pagger](https://github.com/meoker/pagger) y verificada contra sus valores.

## Características

- **Escucha en vivo** en la frecuencia del modelo elegido (OOK).
- Usa el **CC1101 externo** si está conectado; si no, el radio interno.
- **Decodifica** cada señal a estación / buscapersonas / acción.
- **Acumula** las capturas en una lista temporal (deduplicadas, hasta 64).
- Aviso con **vibración y LED** en cada captura nueva.
- Genera `.sub` (tipo *Key File*, compatible con la app Sub-GHz del Flipper):
  - **Hacer sonar** un buscapersonas concreto.
  - **Guardar tal cual** la acción capturada.
  - **Turn-off / Desync** de toda la estación.
- Los ficheros se guardan en `/ext/subghz/pagger/<modelo>/`.

## Cómo funciona

1. **Apps → Sub-GHz → Pagger Sniffer**.
2. Elige el modelo. Empieza una sesión de capturas nueva.
3. **Escuchando**: acerca el Flipper a la base mientras llaman a un buscapersonas.
   Cada señal válida se añade a la lista (vibra y parpadea).
4. Pulsa **Atrás** para ver la lista de capturas.
5. Elige una captura y genera el `.sub` que necesites.
6. Envíalo desde **Sub-GHz → Saved**.

Es un *Key File* estándar: el Flipper se encarga de modular la señal con su
propio protocolo Princeton / SMC5326.

## Requisitos

- Flipper Zero con firmware **oficial** o **Momentum** (u otro basado en el SDK
  estándar de Sub-GHz).
- Un PC con Python 3.8+ para compilar. La compilación ocurre **en el PC**; el
  Flipper solo ejecuta el `.fap` resultante.

## Compilación e instalación

### Opción A — `ufbt` (recomendada)

[`ufbt`](https://pypi.org/project/ufbt/) (micro Flipper Build Tool) descarga el
SDK adecuado y compila la app sin necesidad de clonar el firmware completo.

```bash
python -m pip install --upgrade ufbt

# Dentro de la carpeta de la app:
cd pagger_sniffer

ufbt            # compila -> dist/pagger_sniffer.fap
ufbt launch     # compila, instala por USB y lanza en el Flipper
```

**Firmware oficial:** `ufbt` baja por defecto el SDK de la última *release*
oficial, así que no hay que configurar nada.

**Momentum:** su SDK no está en el servidor de actualizaciones oficial. Tienes
dos vías:

- Si tienes el árbol de Momentum compilado, apunta `ufbt` a su SDK local (así se
  garantiza que la API coincide exactamente con tu firmware):

  ```bash
  ufbt update -t f7 --local=/ruta/a/Momentum-Firmware/dist/f7-C/flipper-z-f7-sdk-mntm-XXX.zip
  ufbt
  ```

- O compílala dentro del árbol de Momentum (Opción B).

### Opción B — dentro del árbol del firmware (`fbt`)

Sirve igual para el firmware oficial y para Momentum; solo cambia el repo que
clonas.

```bash
# Oficial:
git clone --recursive https://github.com/flipperdevices/flipperzero-firmware.git
# Momentum:
git clone --recursive https://github.com/Next-Flip/Momentum-Firmware.git

# Copia la app a applications_user/
cp -r pagger_sniffer <firmware>/applications_user/

cd <firmware>
./fbt fap_pagger_sniffer                               # solo compila
./fbt launch APPSRC=applications_user/pagger_sniffer   # compila, instala y lanza
```

En Windows usa `fbt.cmd` en lugar de `./fbt`.

### Script incluido

El repo trae [`build.sh`](build.sh) para automatizar la Opción A con `ufbt`:

```bash
./build.sh            # solo compila
./build.sh install    # compila, instala por USB y lanza en el Flipper
```

Funciona en Linux, macOS y en Windows con Git Bash. Si `ufbt` no está instalado,
el script avisa de cómo instalarlo.

## Créditos

- Algoritmos de codificación basados en
  [Pagger](https://github.com/meoker/pagger) de [meoker](https://github.com/meoker).
- Estructura de recepción Sub-GHz inspirada en la app *Weather Station* del
  firmware del Flipper Zero.
