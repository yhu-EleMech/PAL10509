import { ConfigLoaderService } from "src/app/portalogic.service";

export function PreloadFactory(configService: ConfigLoaderService) {
  return () => configService.initialize();
}
