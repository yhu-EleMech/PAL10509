# Portalogic Station Client Installation

## Ubuntu

- `apt install nodejs-dev node-gyp libssl1.0-dev`
- `apt install npm`
- `apt install nodejs`
  - Install Guide: <https://github.com/nodesource/distributions/blob/master/README.md#installation-instructions>
- `apt install gulp`

## Angular

### Installation

- Angular / General
  - `npm i @angular/cli @angular/core @angular/forms terser typescript lodash @types/lodash @schematics/angular chance @types/chance bootstrap`
- Progress
  - `ng add @progress/kendo-angular-inputs`
  - `ng add @progress/kendo-angular-notification`
  - `ng add @progress/kendo-angular-dropdowns`
  - `ng add @progress/kendo-angular-indicators`
- Keypress.js: <https://github.com/dmauro/Keypress>, NPM: <https://www.npmjs.com/package/keypress.js>
  - `npm i keypress.js @types/keypress.js`
- logging <https://github.com/dbfannin/ngx-logger#readme>
  - `npm i ngx-logger`
- touchscreen keyboard <https://github.com/hodgef/simple-keyboard>
  - `npm i simple-keyboard simple-keyboard-layouts`
- Font Awesome Pro <https://fontawesome.com/how-to-use/on-the-web/setup/using-package-managers#installing-pro>, <https://github.com/FortAwesome/angular-fontawesome>
  - `ng add @fortawesome/angular-fontawesome`
  - `npm config set "@fortawesome:registry" https://npm.fontawesome.com/ && npm config set "//npm.fontawesome.com/:_authToken" B29BF405-CAF3-4A9F-996A-AB9B853A9C9A`
  - `npm i @fortawesome/fontawesome-pro @fortawesome/pro-duotone-svg-icons @fortawesome/pro-light-svg-icons @fortawesome/pro-regular-svg-icons`
  - How to use Pro Duotone Icons: <https://github.com/FortAwesome/angular-fontawesome/blob/master/docs/usage/using-other-styles.md#pro-only-duotone-icons>
    - coloring them: <https://fontawesome.com/how-to-use/on-the-web/styling/duotone-icons>
- Inactivity Logout <https://github.com/vespertilian/inactivity-countdown-timer>
  - `npm i inactivity-countdown-timer`

### Create App (client directory)

- `ng new myProject --style=scss --routing=true`

#### Angular Generate Commands

- Components
  - `ng g c home`
  - `ng g c page-not-found`
  - `ng g c enter-access-number`
  - `ng g c enter-pin`
  - `ng g c account-volume`
  - `ng g c enter-volume`
  - `ng g c product-type`
  - `ng g c dispensing`
  - `ng g c thank-you`
  - `ng g c closed`
  - `ng g c fault`
  - `ng g c enter-manifest`
  - `ng g c pickups/add-pickup`
  - `ng g c pickups/add-wg-pickup`
  - `ng g c pickups/confirm-pickups`
  - `ng g c pickups/select-single-waste-gen`
  - `ng g c pickups/confirm-single-waste-gen`
  - `ng g c pickups/enter-wg-volume`
  - `ng g c field-entry`
  - `ng g c network`
  - `ng g c receipt`
  - `ng g c please-wait`
  - `ng g c select-lang`
  - `ng g c enter-spare1`
  - `ng g c enter-spare2`
  - `ng g c enter-spare3`
  - `ng g c enter-spare4`
  - `ng g c enter-spare5`
  - `ng g c enter-spare9`
  - `ng g c enter-spare12`
  - `ng g c enter-spare13`
  - `ng g c enter-spare14`
  - `ng g c tank-flush`
  - `ng g c countdown`
- Other
  - `ng g service portalogic`
  - `ng g interceptor http-error`
  - `ng g guard auth admin-auth`

## General

- `npm i -g @angular/cli`
- `npm i rxjs rxjs-compat @angular/http`

## Kendo-UI (Progress)

- `ng add @progress/kendo-angular-buttons @progress/kendo-angular-dropdowns @progress/kendo-data-query @progress/kendo-angular-ripple @progress/kendo-angular-layout`
- `npm i @progress/kendo-theme-material @progress/kendo-licensing`
- `npx kendo-ui-license activate` <https://www.telerik.com/kendo-angular-ui/components/my-license/#login>

## Commands

### Angular Commands (ng)

- `ng --version` // show angular version
- `ng update --all --force` // update all angular packages (ignore peer dependency errors)
- `ng build --prod --aot` // build for production
- `ng serve --host 0.0.0.0` // allow outside PC's access to the app

### Kendo Node.js commands

- `ncu -u -f /^@progress/` // check progress widget versions

### Node Commands

- `node -v` // show node version

### NPM Commands (Node Package Manager)

- `npm -v` // show npm version
- `npm i -g npm` // update npm version
- `npm update` # update all packages in the app
- npm i [package]@[version] // install specific version of a package
- `npm ls @progress/kendo-angular-scheduler` // show version of a package
- `npm i --package-lock-only` // only create `package-lock.json` file

#### Install dependencies

- `npm i -g npm-install-peers`
- `npm-install-peers`
- `npm i @angular/cli@latest` // install latest version of angular cli

### Typescript Commands

- `tsc -v` // show typescript version

## Github

- `git config --global user?.email "your github login email address"` // set email address
- `git config --global user?.email` // check email address

## pm2

- Github: <https://github.com/Unitech/pm2>
- `npm i pm2 pm2-logrotate -g`
- `pm2 ls` // list all running applications
- `pm2 stop palWSS`
- `pm2 restart palWSS`
- `pm2 delete palWSS`
- `pm2 describe palWSS`
- `pm2 monit` // monitor logs, custom metrics, & application information
- update pm2
  - `npm i pm2@latest -g`
  - `pm2 update`

## Troubleshooting

- `ERROR in The Angular Compiler requires TypeScript >=3.9.2 and <4.1.0 but 4.1.3 was found instead.`
  - `npm i typescript@">=4.8.2 <4.9.0"`
