const clientID = "WebRiego_" + parseInt(Math.random()*10000);
const client = new Paho.MQTT.Client(CONFIG.BROKER, CONFIG.PORT, clientID);
let bombaEncendida = false;

client.onConnectionLost = function(responseObject){
    console.log("Conexión perdida" + responseObject.errorMessage);
    document.getElementById("estado-wifi").innerText = "Desconectado";
    document.getElementById("estado-wifi").style.color = "red";
};

client.onMessageArrived = function(message){
    const topic = message.destinationName;
    const payload = message.payloadString;

    if(topic == CONFIG.TOPIC_ESTADO){
        document.getElementById("estado").innerText = payload;
        const btn = document.getElementById("btn-manual");

        if(payload.includes("Encendida")){
            document.getElementById("estado").style.color = "green";
            bombaEncendida = true;

            btn.innerText = "DESACTIVAR RIEGO";
            btn.style.backgroundColor = "orange";
        }else{
            document.getElementById("estado").style.color = "gray";
            bombaEncendida = false;

            btn.innerText = "ACTIVAR RIEGO";
            btn.style.backgroundColor = "#00a8ff";
        }
    }else if(topic == CONFIG.TOPIC_CONFIG){
        console.log("Configuración recibida" + payload);
        try{
            const config = JSON.parse(payload);
            document.getElementById("hora-riego").innerText = config.inicio + " a " + config.fin;

            for(let i=0; i<=6; i++){
                let diaElement = document.getElementById("d"+i);
                diaElement.style.fontWeight = "normal";
                diaElement.style.color = "gray";
            }

            config.dias.forEach(dia => {
                let diaElement = document.getElementById("d"+dia);
                if(diaElement){
                    diaElement.style.fontWeight = "bold";
                    diaElement.style.color = "blue";
                }
            });
        } catch(e){
            console.error("JSON ERROR", e);
        }
    }
};

function conectarMQTT(){
    document.getElementById("estado-wifi").innerText = "Conectando...";
    client.connect({
        onSuccess: function(){
            console.log("conexión exitosa al broker");
            document.getElementById("estado-wifi").innerText = "Conectado";
            document.getElementById("estado-wifi").style.color = "green";

            client.subscribe(CONFIG.TOPIC_ESTADO);
            client.subscribe(CONFIG.TOPIC_CONFIG);
        },
        onFailure: function(message){
            console.log("conexión fallida" + message.errorMessage);
            document.getElementById("estado-wifi").innerText = "Error Conexión";
        }
    });
}

function toggleManual(){
    let mensaje;
    if(bombaEncendida){
        mensaje = "OFF";
    }else{
        mensaje = "ON";
    }

    console.log("Riego manual activado");

    let message = new Paho.MQTT.Message(mensaje);
    message.destinationName = CONFIG.TOPIC_BOMBA;

    client.send(message);
}

function editar(){
    document.getElementById("horario-editar").style.display = "block";
}

function cancelarEdit(){
    document.getElementById("horario-editar").style.display = "none";
}

function guardarCambios(){
    const inicio = document.getElementById("inicio").value;
    const fin = document.getElementById("fin").value;

    const checkboxes = document.querySelectorAll('.chk-dia:checked');
    const diasSeleccionados = [];

    //lista numérica
    checkboxes.forEach((checkbox) => {
        diasSeleccionados.push(parseInt(checkbox.value));
    });

    if(inicio === "" || fin === "" || diasSeleccionados.length === 0){
        alert("Datos incompletos");
        return;
    }

    const nuevaConfig = {
        dias: diasSeleccionados,
        inicio: inicio,
        fin: fin
    };

    const jsonString = JSON.stringify(nuevaConfig);
    const message = new Paho.MQTT.Message(jsonString);
    message.destinationName = CONFIG.TOPIC_CONFIG;
    message.retained = true;
    client.send(message);
    console.log("Horario enviado:", jsonString);
    alert("Horario guardado correctamente");
    cancelarEdit();
}

window.onload = function(){
    conectarMQTT();
};