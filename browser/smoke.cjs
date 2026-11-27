const assert = require('node:assert/strict');
const createCpuDemo = require(process.argv[2]);
(async () => {
  const lines = [];
  const m = await createCpuDemo({print: line => lines.push(line)});
  const call = (name, ...args) => m.ccall(name, 'number', args.map(() => 'number'), args);
  assert.equal(call('demo_reset', 32, 4, 2), 1);
  function load(source) {
    lines.length = 0;
    m.FS.writeFile('/demo.lc', source);
    assert.equal(call('demo_assemble'), 1);
    const hex = lines.join('').replace(/\s/g, '');
    assert.match(hex, /^(?:[0-9a-f]{8})+$/i);
    const id = call('demo_next_id');
    m.FS.writeFile(`/program-${id}.bin`, new Uint8Array(Buffer.from(hex, 'hex')));
    assert.equal(call('demo_load'), id);
  }
  load('addi $t0 $zero 5\naddi $t1 $zero 3\nadd $v0 $t0 $t1\nhalt\n');
  load('addi $t0 $zero 9\nhalt\n');
  assert.equal(call('demo_active'), 0);
  assert.equal(call('demo_step'), 0);
  assert.equal(call('demo_reg', 6), 5);
  assert.equal(call('demo_step'), 0);
  assert.equal(call('demo_active'), 1);
  assert.equal(call('demo_step'), 0);
  assert.equal(call('demo_reg', 6), 9);
  assert.equal(call('demo_step'), 1);
  assert.equal(call('demo_active'), 0);
  assert.equal(call('demo_reg', 6), 5);
  assert.equal(call('demo_reg', 7), 3);
  assert.equal(call('demo_step'), 0);
  assert.equal(call('demo_reg', 2), 8);
  assert.equal(call('demo_step'), 1);
  assert.equal(call('demo_active'), -1);
  assert.equal(call('demo_reset', 16, 2, 1), 1);
  assert.equal(call('demo_memory_size'), 16);
  console.log('WebAssembly smoke test passed: assembly, registers, scheduling, context restoration and reset.');
})().catch(error => { console.error(error); process.exitCode = 1; });
