# Mini Ground Control Station

Small Qt pet project for interview prep:

- Qt Widgets dashboard UI
- UDP telemetry receiver on `:45454`
- JSON parser kept separate from transport
- network worker isolated in `QThread`
- UI updates via signals/slots

## Sample telemetry payload

```json
{ "lat": 55.75, "lon": 37.61, "alt": 120, "speed": 15 }
```

## Run fake sender

```bash
python scripts/fake_telemetry_sender.py
```

## Standalone deployment on Windows

Deploy Qt and MinGW runtime files next to the built executable:

```powershell
& "C:\Qt\6.11.0\mingw_64\bin\windeployqt.exe" "C:\Users\Admin\Documents\Projects\Qt\TestProject\untitled\build\check-build\appuntitled.exe"
```

After that, `appuntitled.exe` can be launched directly from `untitled/build/check-build` without adding Qt paths to `PATH`.

## Architecture

```text
MainWindow
  -> TelemetryMapWidget
  -> TelemetryController
      -> UdpTelemetryWorker
          -> TelemetryParser
```
