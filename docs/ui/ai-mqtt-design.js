/* Offline conceptual UI, no network or real credentials. */
const DATA={
  "flow": [
    [
      "ESP32",
      "ai/memory/query",
      "Solicita incidentes anteriores del ventilador."
    ],
    [
      "MQTT Broker",
      "Routing",
      "Entrega la solicitud al servicio de memoria."
    ],
    [
      "Memory Service",
      "Database query",
      "Consulta los incidentes del dispositivo."
    ],
    [
      "Supabase / LAN",
      "Query result",
      "Devuelve tres registros relevantes."
    ],
    [
      "MQTT Broker",
      "ai/memory/result",
      "Entrega el historial al ESP32."
    ],
    [
      "AI Engine",
      "Direct HTTPS",
      "Envía contexto histórico y telemetría al modelo."
    ],
    [
      "AI Agent",
      "Analysis",
      "Genera una respuesta contextualizada."
    ],
    [
      "MQTT Broker",
      "ai/memory/write",
      "Envía la interacción a almacenamiento."
    ],
    [
      "Memory Service",
      "ai/memory/ack",
      "Confirma el guardado durable."
    ]
  ],
  "chat": [
    [
      "¿Cuál es el estado actual de la temperatura?",
      "La lectura ilustrativa es 25,25 °C. Consultaría los umbrales configurados."
    ],
    [
      "¿Por qué aumentó el PWM?",
      "La temperatura era estable. Compararía umbrales y curva antes de atribuir la causa."
    ],
    [
      "¿Qué problemas ha tenido este equipo?",
      "Consultaría la memoria histórica para recuperar incidencias relevantes."
    ]
  ],
  "tables": [
    [
      "devices",
      "Identidad y características"
    ],
    [
      "telemetry",
      "Mediciones y estados"
    ],
    [
      "config_snapshots",
      "Configuración no sensible"
    ],
    [
      "ai_conversations",
      "Sesiones de conversación"
    ],
    [
      "ai_messages",
      "Preguntas y respuestas"
    ],
    [
      "ai_alerts",
      "Alertas y observaciones"
    ],
    [
      "ai_memory",
      "Contexto, resúmenes y conocimientos"
    ],
    [
      "diagnostic_events",
      "Incidencias y diagnósticos"
    ]
  ],
  "topics": [
    [
      "telemetry",
      "Existente · publicación"
    ],
    [
      "control",
      "Existente · suscripción, solo registro"
    ],
    [
      "ai/memory/write",
      "Guardar"
    ],
    [
      "ai/memory/ack",
      "Confirmar commit de BD"
    ],
    [
      "ai/memory/query",
      "Consultar historial"
    ],
    [
      "ai/memory/result",
      "Historial recuperado"
    ],
    [
      "ai/alerts",
      "Alertas consultivas"
    ],
    [
      "ai/chat/request",
      "Chat futuro · solicitud"
    ],
    [
      "ai/chat/response",
      "Chat futuro · respuesta"
    ]
  ]
};
(function(){
const $=id=>document.getElementById(id);
function make(tag,text,cls){const e=document.createElement(tag);e.textContent=text;if(cls)e.className=cls;return e;}
for(const [name,desc] of DATA.topics){const r=make('div','','topic');r.append(make('code',name),make('span',desc,'muted'));$('topics').append(r);}
for(const [name,desc] of DATA.tables){const r=make('div','','topic');r.append(make('code',name),make('span',desc,'muted'));$('tables').append(r);}
let step=0;
function flow(){const [actor,topic,desc]=DATA.flow[step];$('actor').textContent=actor;$('flow-topic').textContent=topic;$('flow-desc').textContent=desc;$('flow-index').textContent=(step+1)+' / '+DATA.flow.length;$('progress').value=step+1;$('prev').disabled=step===0;$('next').textContent=step===DATA.flow.length-1?'Reiniciar':'Siguiente';$('flow-list').replaceChildren(...DATA.flow.map((e,i)=>make('li',e[0]+' · '+e[1],i===step?'current':i<step?'done':'')));}
$('prev').onclick=()=>{if(step>0)step--;flow()};$('next').onclick=()=>{step=(step+1)%DATA.flow.length;flow()};flow();
function chat(){const [q,a]=DATA.chat[Number($('question').value)];$('q').textContent=q;$('answer').textContent=a;}$('question').onchange=chat;chat();
function calc(){const extra=Number($('extra').value),total=1800+extra+70;$('extra-value').textContent=extra+' B';$('total').textContent=total+' B';$('combined').value=Math.min(total,2048);$('combined').classList.toggle('over',total>2048);$('fit').textContent=extra+70<=2048?'Cabe por separado':'Requiere reducir o dividir';$('combined-status').textContent=total>2048?'No cabe en un paquete':'Cabe en un paquete';}$('extra').oninput=calc;calc();
})();
