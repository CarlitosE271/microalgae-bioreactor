// Versión usada para registrar data/Bioreactor_1.csv. Se conserva tal cual para que
// el repositorio refleje cómo se generaron los datos.
//
// BUG encontrado: `valor || ""` convierte un 0 en celda vacía (en JavaScript, 0 es "falso").
// Cuando el ESP32 enviaba co2 = 0.0 o nh3 = 0.0, la celda quedaba vacía. Por eso ~19 % de
// las filas del CSV tienen CO2 y NH3 vacíos
//
// Corrección para futuros registros:
//   var valor = function (x) { return (x === undefined || x === null) ? "" : x; };
//   sheet.appendRow([new Date(), valor(data.temperatura), valor(data.luminosidad),
//                    valor(data.co2), valor(data.nh3)]);

function doPost(e) {
  var sheet = SpreadsheetApp.getActiveSheet();
  var data = JSON.parse(e.postData.contents);
  sheet.appendRow([
    new Date(),
    data.temperatura || "",
    data.luminosidad || "",
    data.co2 || "",
    data.nh3 || ""
  ]);
  return ContentService.createTextOutput("OK");
}