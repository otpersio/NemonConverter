# ÑemonConverter

Plugin VST3 para FL Studio: pegas el link de YouTube, lo convierte a MP3, detecta BPM y key,
y lo arrastras desde el plugin directo a la Playlist.

## Obtener el plugin ya compilado (sin instalar nada)

1. Crea un repo en https://github.com/new (por ejemplo `NemonConverter`).
2. Sube esta carpeta (en una terminal, dentro de la carpeta):
   ```
   git init
   git add .
   git commit -m "NemonConverter"
   git branch -M main
   git remote add origin https://github.com/TU_USUARIO/NemonConverter.git
   git push -u origin main
   ```
3. En el repo entra a la pestana **Actions**, abre la ejecucion "Build NemonConverter (Windows VST3)"
   y espera unos 10 minutos.
4. Abajo de todo, en **Artifacts**, descarga `NemonConverter-Windows`, descomprime.
5. Clic derecho en `install.bat` > **Ejecutar como administrador**.
   Copia el VST3 a `C:\Program Files\Common Files\VST3` y deja `yt-dlp.exe`, `ffmpeg.exe` y `ffprobe.exe`
   en `%APPDATA%\NemonConverter\tools`.
6. FL Studio: Options > Manage plugins > Find installed plugins.

## Usar

Carga **NemonConverter** como efecto en un canal del Mixer (no altera el audio), pega el link,
toca **Convertir a MP3** y arrastra la zona rosa a la Playlist.
Los MP3 quedan en `Documentos\NemonConverter` con el nombre `Titulo [Am 140BPM].mp3`.

## Compilar a mano (opcional)

Requiere Visual Studio 2022 (C++), CMake y Git:
```
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

## Notas

- En el listado de FL el archivo y el plugin pueden verse como "NemonConverter" (sin Ñ) porque Windows y los
  hosts a veces fallan con caracteres no ASCII en nombres de plugin. La interfaz si muestra ÑemonConverter.
- Si Ctrl+V no funciona dentro de la ventana (FL a veces captura el teclado), usa el boton **Pegar**.
- BPM y key son estimaciones; en trap/drill el BPM puede salir al doble o a la mitad.
- Respeta los terminos de YouTube y la licencia de cada beat.
- Si un video falla, actualiza `yt-dlp.exe` (YouTube cambia seguido); volver a ejecutar el workflow baja la ultima version.
