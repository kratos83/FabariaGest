(function(){
  var radice=document.documentElement,pulsanti=[].slice.call(document.querySelectorAll('.temi button'));
  var sistema=window.matchMedia&&window.matchMedia('(prefers-color-scheme:dark)');
  function segna(){
    var t=radice.getAttribute('data-tema')||(sistema&&sistema.matches?'scuro':'chiaro');
    pulsanti.forEach(function(p){p.setAttribute('aria-pressed',p.value===t);});
  }
  pulsanti.forEach(function(p){p.addEventListener('click',function(){
    radice.setAttribute('data-tema',p.value);
    try{localStorage.setItem('tema',p.value);}catch(e){}
    segna();
  });});
  if(sistema&&sistema.addEventListener)sistema.addEventListener('change',segna);
  segna();
  [].forEach.call(document.querySelectorAll('.sch img'),function(i){
    var prova=new Image();
    prova.onerror=function(){i.parentNode.classList.add('manca');};
    prova.src=i.getAttribute('src');
  });
  var campo=document.getElementById('cerca'),esiti=document.getElementById('risultati'),corpo=document.getElementById('contenuto');
  function piano(t){return t.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'');}
  campo.addEventListener('input',function(){
    var q=piano(campo.value.trim());
    esiti.style.display=q?'block':'none';
    corpo.style.display=q?'none':'';
    if(!q)return;
    var trovate=PAGINE.filter(function(p){return piano(p.t+' '+p.x).indexOf(q)>=0;});
    esiti.innerHTML='<h2>'+RISULTATI+': '+trovate.length+'</h2><div class="schede">'+trovate.map(function(p){
      return '<a href="'+RADICE+p.u+'"><b>'+p.t+'</b></a>';}).join('')+'</div>';
  });
})();
