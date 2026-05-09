const tempText = document.getElementById("temp");
const humText = document.getElementById("hum");
const warning = document.getElementById("warning");

const ctx = document.getElementById('tempChart');

let labels = [];
let tempData = [];

const chart = new Chart(ctx, {
    type: 'line',

    data: {
        labels: labels,

        datasets: [{
            label: 'Temperature',

            data: tempData,

            borderColor: '#00a896',

            backgroundColor: 'rgba(0,168,150,0.2)',

            fill: true,

            tension: 0.4
        }]
    }
});

async function getData(){

    try{

        const response = await fetch("http://172.17.161.94/data");

        const data = await response.json();

        tempText.innerHTML = data.temperature + " °C";

        humText.innerHTML = data.humidity + " %";

        if(data.temperature >= 35){

            warning.innerHTML = "⚠ HIGH TEMPERATURE WARNING";

        }
        else{

            warning.innerHTML = "";
        }

        const time = new Date().toLocaleTimeString();

        labels.push(time);

        tempData.push(data.temperature);

        if(labels.length > 10){

            labels.shift();
            tempData.shift();
        }

        chart.update();

    }
    catch(error){

        console.log(error);
    }
}

setInterval(getData,2000);