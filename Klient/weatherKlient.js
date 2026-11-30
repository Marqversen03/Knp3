const baseURL = "http://172.16.15.2:8080";

function makeFrame()
{
    return {
        "ID":parseInt(document.getElementById("id").value, 10),

        "Date":parseInt(document.getElementById("date").value, 10),

        "Time":document.getElementById("time").value,

        "Place":
        {
            "Place name":document.getElementById("placename").value,

            "Latitude":parseFloat(document.getElementById("latitude").value),

            "Longitude":parseFloat(document.getElementById("longitude").value)
        },

        "Temp":parseFloat(document.getElementById("temp").value),

        "Humidity":parseInt(document.getElementById("humidity").value, 10)
    };
}

function displayTable(data)
{
    const tableBody = document.getElementById("weatherTableBody");

    tableBody.innerHTML = "";

    let records;

    if (Array.isArray(data)) {

        records = data;

    } else {

        records = [data];
    }

    for (let i = 0; i < records.length; i++)
    {
        const weather = records[i];

        const row = document.createElement("tr");

        row.innerHTML =
        `
        <td>${weather.ID}</td>
        <td>${weather.Date}</td>
        <td>${weather.Time}</td>
        <td>${weather.Place["Place name"]}</td>
        <td>${weather.Place["Latitude"]}</td>
        <td>${weather.Place["Longitude"]}</td>
        <td>${weather.Temp}</td>
        <td>${weather.Humidity}</td>
        `;

        tableBody.appendChild(row);
    }
}

// Functions based on knp lecture12 javascript& axios

function getData()
{
    axios.get(baseURL + "/").then(response =>
    {
        displayTable(response.data);
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function getDataById()
{
    const id =
        document.getElementById("id").value;

    axios.get(baseURL + "/id/" + id)
    .then(response =>
    {
        displayTable(response.data);
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function getDataByDate()
{
    const date =
        document.getElementById("date").value;

    axios.get(baseURL + "/date/" + date)
    .then(response =>
    {
        displayTable(response.data);
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function getThree()
{
    axios.get(baseURL + "/three")
    .then(response =>
    {
        displayTable(response.data);
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function postData()
{
    axios.post(baseURL + "/",makeFrame())
    .then(response =>
    {
        getData();
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function putData()
{
    const id = document.getElementById("id").value;

    axios.put(baseURL + "/id/" + id,makeFrame())
    .then(response =>
    {
        getData();
    })
    .catch(error =>
    {
        console.error(error);
    });
}

function deleteData()
{
    const id = document.getElementById("id").value;

    axios.delete(baseURL + "/id/" + id)
    .then(response =>
    {
        getData();
    })
    .catch(error =>
    {
        console.error(error);
    });
}
function connectWebSocket()
{
    const socket =new WebSocket("ws://172.16.15.2:8080/chat");

    socket.addEventListener("open", function ()
        {
            console.log("WebSocket connected");
        });

    socket.addEventListener("message",function(message)
        {
            getData();
        });
}

connectWebSocket();