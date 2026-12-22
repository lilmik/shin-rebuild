import inputDevice from '@ohos.multimodalInput.inputDevice';
import sdl from 'libSDL3.so';

@Entry
@Component
struct Index {
  // The bundled SDL3 OHOS backend only provides virtual joysticks. Use the
  // system device list for overlay visibility without changing input mapping.
  private revision: number = 0;
  private changed = (): void => { this.refreshGamepads(); };

  private async refreshGamepads(): Promise<void> {
    const revision = ++this.revision;
    let connected = false;
    try {
      const ids = await inputDevice.getDeviceList();
      for (let id of ids) {
        const device = await inputDevice.getDeviceInfo(id);
        if (device.sources.includes('joystick')) {
          connected = true;
          break;
        }
      }
    } catch (err) {
      connected = false;
    }
    if (revision === this.revision) {
      sdl.gamepadPresence(connected);
    }
  }

  aboutToAppear(): void {
    try {
      inputDevice.on('change', this.changed);
    } catch (err) {
      return;
    }
    this.refreshGamepads();
  }

  aboutToDisappear(): void {
    ++this.revision;
    sdl.gamepadPresence(false);
    try {
      inputDevice.off('change', this.changed);
    } catch (err) {}
  }

  build() {
    Row() {
      Column() {
        XComponent({ id: 'SDL_XComponent', type: XComponentType.SURFACE, libraryname: 'SDL3' }).id('SDL_XComponent')
      }
      .width('100%')
    }
    .height('100%')
  }
}
