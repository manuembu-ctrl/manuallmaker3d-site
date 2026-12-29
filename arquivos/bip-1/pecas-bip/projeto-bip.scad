/*
 PROJETO BIP - versão ajustada para tablet 200 x 120 x 12 mm
 Corpo com vão interno livre de 150 x 140 x 85 mm.
 Modelo fixo, sem motores. Unidades em mm.
 Selecione uma peça em peca e exporte STL (F6 > Exportar STL).
*/
$fn=64;
peca="moldura_cabeca";

// TABLET: dimensão útil informada + folga de montagem
 tablet_w=200; tablet_h=120; tablet_t=12;
 tablet_clearance=1.5; wall=3; bezel=14;
 head_depth=30;

// CORPO: dimensões INTERNAS livres solicitadas
 body_inner_w=150; // largura X
 body_inner_h=140; // altura Y
 body_inner_d=85;  // profundidade Z
 body_wall=3;

// Base e acabamento: dimensões preliminares de projeto
 base_w=190; base_d=160; base_h=12;

module rbox(x,y,z,r=5) {
  minkowski(){ cube([x-2*r,y-2*r,z-2*r],center=true); sphere(r=r); }
}

module moldura_cabeca(){
  ow=tablet_w+2*bezel+2*wall;
  oh=tablet_h+2*bezel+2*wall;
  difference(){
    rbox(ow,oh,6,2.5);
    cube([tablet_w-2,tablet_h-2,10],center=true);
    for(x=[-ow/2+9,ow/2-9], y=[-oh/2+9,oh/2-9])
      translate([x,y,0]) cylinder(h=10,d=3.2,center=true);
  }
}

module caixa_traseira_cabeca(){
  iw=tablet_w+2*tablet_clearance;
  ih=tablet_h+2*tablet_clearance;
  ow=iw+2*wall; oh=ih+2*wall;
  difference(){
    rbox(ow,oh,head_depth,6);
    // cavidade aberta na frente; parede traseira de 3 mm
    translate([0,0,wall/2]) rbox(iw,ih,head_depth-wall,4);
    // recorte para cabo no centro da borda inferior
    translate([0,-oh/2+1,0]) cube([24,wall+3,10],center=true);
    // aberturas de ventilação na traseira
    for(x=[-45:15:45])
      translate([x,oh/2-1,-head_depth/2+wall+1]) cube([7,wall+3,12],center=true);
  }
  // colunas de fixação alinhadas à moldura
  for(x=[-ow/2+7,ow/2-7], y=[-oh/2+7,oh/2-7])
    difference(){
      translate([x,y,head_depth/2-7]) cylinder(h=10,d=9,center=true);
      translate([x,y,head_depth/2-7]) cylinder(h=12,d=3.2,center=true);
    }
}

module presilhas_tablet(){
  // Quatro presilhas removíveis prendem o tablet sem pressionar a tela.
  for(x=[-1,1], y=[-1,1])
    translate([x*102,y*62,0]) difference(){
      cube([14,14,3],center=true);
      cylinder(h=5,d=3.2,center=true);
    }
}

module corpo(){
  ow=body_inner_w+2*body_wall;
  oh=body_inner_h+2*body_wall;
  od=body_inner_d+body_wall; // 3 mm de fundo; topo aberto
  difference(){
    rbox(ow,oh,od,5);
    // vão interno livre: 150 x 140 x 85 mm, aberto no topo
    translate([0,0,body_wall/2]) rbox(body_inner_w,body_inner_h,body_inner_d,3);
    // grelhas laterais de ventilação
    for(z=[-28:14:28], y=[-48:24:48]){
      translate([ow/2-1,y,z]) cube([body_wall+3,12,5],center=true);
      translate([-ow/2+1,y,z]) cube([body_wall+3,12,5],center=true);
    }
    // passagem de cabos na parede traseira
    translate([0,oh/2-1,-od/2+8]) cube([30,body_wall+3,14],center=true);
  }
  // quatro bosses com furo piloto M3 no fundo
  for(x=[-ow/2+9,ow/2-9], y=[-oh/2+9,oh/2-9])
    difference(){
      translate([x,y,-od/2+body_wall+5]) cylinder(h=10,d=9,center=true);
      translate([x,y,-od/2+body_wall+5]) cylinder(h=12,d=2.7,center=true);
    }
}

module tampa_corpo(){
  w=body_inner_w+2*body_wall; h=body_inner_h+2*body_wall;
  difference(){
    rbox(w+1,h+1,4,1.5);
    for(x=[-w/2+9,w/2-9], y=[-h/2+9,h/2-9])
      translate([x,y,0]) cylinder(h=6,d=3.2,center=true);
  }
}

module pescoco_fixo(){
  difference(){
    cylinder(h=35,d=58);
    translate([0,0,-1]) cylinder(h=37,d=18);
  }
  translate([0,0,35]) cylinder(h=5,d=78);
}

module base_ventilada(){
  difference(){
    rbox(base_w,base_d,base_h,5);
    // grelha central de ventilação
    for(x=[-65:18:65]) translate([x,0,0]) cube([8,base_d-32,base_h+2],center=true);
    // furos para fixação da base ao corpo
    for(x=[-base_w/2+14,base_w/2-14], y=[-base_d/2+14,base_d/2-14])
      translate([x,y,0]) cylinder(h=base_h+2,d=3.4,center=true);
  }
}

module lateral_decorativa(){
  difference(){
    rbox(12,140,48,5);
    for(y=[-52:17:52]) translate([0,y,0]) cube([14,3,34],center=true);
  }
}

if(peca=="moldura_cabeca") moldura_cabeca();
else if(peca=="caixa_cabeca") caixa_traseira_cabeca();
else if(peca=="presilhas_tablet") presilhas_tablet();
else if(peca=="corpo") corpo();
else if(peca=="tampa_corpo") tampa_corpo();
else if(peca=="pescoco") pescoco_fixo();
else if(peca=="base") base_ventilada();
else if(peca=="lateral_decorativa") lateral_decorativa();
else echo("Peça não reconhecida.");
