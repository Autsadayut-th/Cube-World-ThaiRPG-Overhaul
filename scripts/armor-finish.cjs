/* Shared finish for both armor packs. Low grades use natural material colours.
   Coordinates are mirrored about X to preserve paired shoulder slots. */
module.exports = function finishArmor(buf, part, tier, base, variant = 0) {
  const [w,h,d] = [0,4,8].map(i => buf.readUInt32LE(i))
  const channels = c => [c>>16, (c>>8)&255, c&255]
  const luma = ([r,g,b]) => (3*r+6*g+b)/10
  const material = channels(base)
  const mid = luma(material)
  const clamp = n => Math.max(1, Math.min(255, Math.round(n)))
  const chest = part === 'chest', shoulder = part.startsWith('shoulder')
  for (let z=0; z<d; z++) for (let y=0; y<h; y++) for (let x=0; x<w; x++) {
    const i = 12+3*(x+w*(y+h*z))
    const original = buf.readUIntBE(i,3)
    if (!original) continue
    const a = Math.floor(Math.abs(x-(w-1)/2))
    const u = Math.floor(Math.abs(y-(h-1)/2))
    const color = channels(original)
    let result
    if (tier <= 2) {
      const shade = Math.max(-32,Math.min(32,luma(color)-mid))
      const seam = chest ? z===3 : shoulder ? z===Math.floor(d/2) : y===1
      const light = (tier===1 ? 0.22 : 0.55)*shade + variant*4 + z*1.5 - a
      const grey = Math.min(154,mid*0.68+29)
      result = material.map(c=>clamp(grey+(c-mid)*0.42+light+(tier===2 && seam ? 24 : 0)))
    } else {
      // Bronze piping, silver runes, then a gold setting with a bright centre.
      const trim = [0,0,0,0xb69164,0x9ccfe1,0xffce56][tier]
      const distance = chest ? a+Math.abs(z-(d-4)) :
        shoulder ? Math.abs(a-5)+u : a+Math.abs(y-3)
      const line = chest ? z===1+a : shoulder ? u===2 : y===1
      let c = original
      if (line || (tier>=4 && distance===2)) c=trim
      if (tier===5 && distance===0) c=0xfff8cf
      result = channels(c).map(v=>clamp(v+z-a-3))
    }
    buf.set(result,i)
  }
}
