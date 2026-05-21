console.log("APP2 STARTED");
import express from "express";

const app = express();
const PORT = 3000;

app.use(express.json());

const tasks = [];

app.get("/tasks", (req, res) => {
    res.json(tasks);
});

app.post("/tasks", (req, res) => {

    const newTask = {
        id: tasks.length + 1,
        title: req.body.title
    };

    tasks.push(newTask);

    res.status(201).json(newTask);

});

app.get("/tasks/:id", (req, res) => {

    const task = tasks.find(
        t => t.id === parseInt(req.params.id)
    );

    if (!task) {
        return res.status(404).json({
            message: "Task not found"
        });
    }

    res.json(task);

});

app.patch("/tasks/:id", (req, res) => {

    const task = tasks.find(
        t => t.id === parseInt(req.params.id)
    );

    if (!task) {
        return res.status(404).json({
            message: "Task not found"
        });
    }

    task.title = req.body.title || task.title;

    res.json(task);

});

app.delete("/tasks/:id", (req, res) => {

    const index = tasks.findIndex(
        t => t.id === parseInt(req.params.id)
    );

    if (index === -1) {
        return res.status(404).json({
            message: "Task not found"
        });
    }

    tasks.splice(index, 1);

    res.json({
        message: "Task deleted"
    });

});
app.get("/", (req, res) => {
    res.send("HOME PAGE WORKS");
});
app.listen(PORT, () => {
    console.log(`Server running on http://localhost:${PORT}`);
});