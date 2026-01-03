const clientID = "WebRiego_" + parseInt(Math.random()*10000);
const client = new Paho.MQTT.Client(CONFIG.BROKER, CONFIG.PORT, clientID);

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
        if(payload.includes("Encendida")){
            document.getElementById("estado").style.color = "green";
        }else{
            document.getElementById("estado").style.color = "gray";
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

window.onload = function(){
    conectarMQTT();
};