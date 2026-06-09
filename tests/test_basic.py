async def test_ping(service_client):
    response = await service_client.get('/ping')
    assert response.status == 200

async def test_todo_create_and_delete(service_client):
    r = await service_client.post('/api/todos', json={'content': 'hello'})
    assert r.status == 201
    todo = r.json()
    assert todo['content'] == 'hello'
    tid = todo['id']

    r = await service_client.delete(f'/api/todos/{tid}')
    assert r.status == 200

    r = await service_client.get('/api/todos')
    items = r.json()['items']
    assert all(item['id'] != tid for item in items)