// Puts the eating lab together: template.html with sprites.json and engine.js in it. Writes eating-lab.html.
//   node art/eating/build.js [out.html]
const fs = require('fs'), path = require('path');
const read = f => fs.readFileSync(path.join(__dirname, f), 'utf8').replace(/\r\n/g, '\n');
const out = process.argv[2] || path.join(__dirname, 'eating-lab.html');
const page = read('template.html')
  .split('__SPRITES__').join(read('sprites.json'))
  .split('__ENGINE__').join(read('engine.js'));
fs.writeFileSync(out, page);
console.log(page.length);
