const apiBase = '/api/todos';

const listEl = document.getElementById('todo-list');
const formEl = document.getElementById('todo-form');
const inputEl = document.getElementById('todo-input');
const statusEl = document.getElementById('status');
const countEl = document.getElementById('count');
const refreshEl = document.getElementById('refresh');
const templateEl = document.getElementById('todo-item');

let busy = false;

function setStatus(message) {
  statusEl.textContent = message;
}

function setBusy(state) {
  busy = state;
  inputEl.disabled = state;
  formEl.querySelector('button[type="submit"]').disabled = state;
}

function formatTime(iso) {
  if (!iso) return '';
  const date = new Date(iso);
  if (Number.isNaN(date.getTime())) return iso;
  return date.toLocaleString(undefined, {
    dateStyle: 'medium',
    timeStyle: 'short',
  });
}

function createItemElement(item) {
  const fragment = templateEl.content.cloneNode(true);
  const element = fragment.querySelector('.todo');
  element.dataset.id = item.id;
  element.querySelector('.todo__content').textContent = item.content;
  element.querySelector('.todo__time').textContent = formatTime(item.created_at);
  return fragment;
}

function renderList(items) {
  listEl.innerHTML = '';
  items.forEach((item) => {
    listEl.appendChild(createItemElement(item));
  });
  countEl.textContent = items.length;
}

async function loadTodos() {
  setStatus('Loading...');
  const response = await fetch(apiBase, { headers: { Accept: 'application/json' } });
  if (!response.ok) {
    throw new Error('Failed to load todos');
  }
  const data = await response.json();
  renderList(data.items || []);
  setStatus('Synced');
}

async function createTodo(content) {
  setStatus('Saving...');
  const response = await fetch(apiBase, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      Accept: 'application/json',
    },
    body: JSON.stringify({ content }),
  });

  if (!response.ok) {
    throw new Error('Failed to create todo');
  }

  const item = await response.json();
  listEl.prepend(createItemElement(item));
  countEl.textContent = listEl.children.length;
  setStatus('Saved');
}

async function deleteTodo(id) {
  setStatus('Deleting...');
  const response = await fetch(`${apiBase}/${id}`, {
    method: 'DELETE',
    headers: { Accept: 'application/json' },
  });

  if (response.status === 404) {
    setStatus('Already deleted');
    return;
  }

  if (!response.ok) {
    throw new Error('Failed to delete todo');
  }

  const itemEl = listEl.querySelector(`[data-id="${id}"]`);
  if (itemEl) {
    itemEl.remove();
  }
  countEl.textContent = listEl.children.length;
  setStatus('Deleted');
}

formEl.addEventListener('submit', async (event) => {
  event.preventDefault();
  const content = inputEl.value.trim();
  if (!content || busy) return;
  setBusy(true);
  try {
    await createTodo(content);
    inputEl.value = '';
    inputEl.focus();
  } catch (error) {
    setStatus(error.message);
  } finally {
    setBusy(false);
  }
});

listEl.addEventListener('click', async (event) => {
  const button = event.target.closest('.todo__delete');
  if (!button || busy) return;
  const itemEl = button.closest('.todo');
  if (!itemEl) return;
  const id = itemEl.dataset.id;
  setBusy(true);
  try {
    await deleteTodo(id);
  } catch (error) {
    setStatus(error.message);
  } finally {
    setBusy(false);
  }
});

refreshEl.addEventListener('click', async () => {
  if (busy) return;
  setBusy(true);
  try {
    await loadTodos();
  } catch (error) {
    setStatus(error.message);
  } finally {
    setBusy(false);
  }
});

(async () => {
  try {
    await loadTodos();
  } catch (error) {
    setStatus(error.message);
  }
})();
