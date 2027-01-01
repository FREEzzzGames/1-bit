/* Compile 3x2 art sheets to native RGB565 flash data. Requires ImageMagick. */
const {execFileSync}=require("node:child_process");
const fs=require("node:fs");
function convert(input,out,name,side) {
  const tiles=[];
  for(let i=0;i<6;i++) {
    const src=execFileSync("magick",[input,"-crop","508x508+"+(2+i%3*512)+"+"+(2+Math.floor(i/3)*512),"+repage","-filter","Lanczos","-resize",side+"x"+side,"-depth","8","rgb:-"]);
    if(src.length!==side*side*3)throw Error("Expected six 512x512 cells");
    let rows=[];
    for(let n=0;n<src.length;n+=3){
      const pixel=((src[n]>>3)<<11)|((src[n+1]>>2)<<5)|(src[n+2]>>3);
      rows.push(pixel+((n/3+1)%side===0?",\n":","));
    }
    tiles.push("{\n"+rows.join("")+"}");
  }
  fs.writeFileSync("firmware/Canopy/"+out+".h","#pragma once\n#include <stdint.h>\nnamespace canopy {\nstatic const uint16_t "+name+"[6]["+side*side+"]={\n"+tiles.join(",\n")+"\n};\n}\n");
}
convert(process.argv[2],"Scenes","landscape",135);
convert(process.argv[3],"People","people",106);
