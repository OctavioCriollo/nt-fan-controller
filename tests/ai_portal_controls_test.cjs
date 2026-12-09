// Regression: approved visual-only AI controls; no writes before acceptance.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const html=fs.readFileSync('include/web-NT.h','utf8');
const start=html.indexOf('<div class="tabpane" id="pane-ai">');
assert(start>=0);
const ai=html.slice(start,html.indexOf('</script>',start)+9);
const cards=[...ai.matchAll(/<section class="ai-module">([\s\S]*?)<\/section>/g)].map(m=>m[1]);
assert.equal(cards.length,5);
const expected=['engine','profile','knowledge','memory'];
for(let i=0;i<4;i++){
  assert.match(cards[i],new RegExp('id="aim-save-'+expected[i]+'" disabled aria-describedby="aim-save-note">Save</button>'));
  assert.equal((cards[i].match(/>Save<\/button>/g)||[]).length,1);
}
assert.match(ai,/id="aim-save-note">Saving is disabled/);
assert.ok(!cards[0].includes('>Test connection</button>'));
assert.ok(cards[3].includes('disabled>Test memory connection</button>'));
assert.match(cards[3], /<b>Remote<\/b><small>External service<\/small>/);
assert.doesNotMatch(cards[3], />\s*(Cloud|Supabase)\s*</i);
assert.ok(cards[4].includes('disabled>Run analysis</button>'));
assert.ok(cards[4].includes('id="aim-preview">Preview configuration draft</button>'));
assert.ok(cards[4].includes('id="aim-draft" hidden'));
assert.ok(!cards[4].includes('>Save'));
assert.equal((ai.match(/>Save<\/button>/g)||[]).length,4);
assert.ok(!ai.slice(ai.indexOf('<script>')).includes('fetch('));
const originalFields=["<select id=\"aim-provider\">","<option value=\"openai\">","<option value=\"anthropic\">","<option value=\"google\">","<option value=\"deepseek\">","<option value=\"compatible\">","<input id=\"aim-model\" maxlength=\"120\" placeholder=\"Model identifier\">","<select id=\"aim-route\">","<option value=\"undecided\">","<option value=\"gateway\">","<option value=\"direct\">","<input id=\"aim-name\" maxlength=\"64\" placeholder=\"Monitoring assistant\">","<textarea id=\"aim-objectives\" maxlength=\"1024\" rows=\"3\" placeholder=\"What should the assistant monitor?\">","<textarea id=\"aim-instructions\" maxlength=\"2048\" rows=\"4\" placeholder=\"Responsibilities, limitations and response style\">","<select id=\"aim-language\">","<option value=\"en\">","<option value=\"es\">","<option value=\"auto\">","<textarea id=\"aim-equipment\" maxlength=\"1024\" rows=\"3\" placeholder=\"Equipment, sensors, channel descriptions and units\">","<textarea id=\"aim-context\" maxlength=\"2048\" rows=\"4\" placeholder=\"Static reference notes; never enter secrets\">","<input type=\"radio\" name=\"aim-memory\" value=\"cloud\" checked>","<input type=\"radio\" name=\"aim-memory\" value=\"lan\">","<input type=\"radio\" name=\"aim-memory\" value=\"device\">","<input id=\"aim-endpoint\" maxlength=\"180\" placeholder=\"https://memory.example.invalid\">","<input id=\"aim-namespace\" maxlength=\"64\" placeholder=\"Device identifier\">","<input type=\"number\" id=\"aim-context-budget\" min=\"1\" max=\"8\" value=\"4\">","<input type=\"checkbox\" id=\"aim-fallback\" checked>","<select id=\"aim-count\">","<option value=\"3\">","<option value=\"5\" selected>","<option value=\"10\">","<select id=\"aim-budget\">","<option value=\"4\">","<option value=\"8\">"];
assert.deepEqual(ai.match(/<(?:input|select|option|textarea)\b[^>]*>/g),originalFields);
// Run the isolated preview script without an HTTP or storage implementation.
const inputs = new Map();
const element = id => {
  if (!inputs.has(id)) inputs.set(id, { value:'', addEventListener(event, fn) { this[event] = fn; }});
  return inputs.get(id);
};
let chosen = 'cloud';
vm.runInNewContext(ai.match(/<script>([\s\S]*?)<\/script>/)[1], {
  document: {
    getElementById: element,
    querySelectorAll: () => [],
    querySelector: () => ({value: chosen}),
  },
});
for (const [wire, display] of [['cloud','remote'], ['lan','lan'], ['device','device']]) {
  chosen = wire;
  element('aim-preview').click();
  const preview = JSON.parse(element('aim-draft').textContent);
  assert.equal(preview.status, 'draft-only');
  assert.equal(preview.memory.primary, display);
}
console.log('PASS: 5 AI cards, 4 disabled Save buttons, all original field/option tags, diagnostics and draft retained; no frontend writes');
