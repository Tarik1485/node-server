import http from "http";
import fs from "fs";

const server = http.createServer((req, res) => {

    if (req.url === "/home") {

        fs.readFile("./pages/home.html", (err, data) => {

            res.writeHead(200, {
                "Content-Type": "text/html"
            });

            res.write(data);
            res.end();

        });

    } else if (req.url === "/contact") {

        fs.readFile("./pages/contact.html", (err, data) => {

            res.writeHead(200, {
                "Content-Type": "text/html"
            });

            res.write(data);
            res.end();

        });

    } else {

        res.writeHead(404, {
            "Content-Type": "text/html"
        });

        res.write("<h1>404 Page Not Found</h1>");
        res.end();

    }

});

server.listen(3000, () => {
    console.log("Server started on http://localhost:3000");
});