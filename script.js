document.addEventListener('DOMContentLoaded', function () {
  const form = document.getElementById('contact-form');
  if (!form) return;

  form.addEventListener('submit', async function (e) {
    e.preventDefault();

    const name = document.getElementById('name').value.trim();
    const email = document.getElementById('email').value.trim();
    const message = document.getElementById('message').value.trim();

    if (!name || !email || !message) {
      alert('Please fill in all fields.');
      return;
    }

    const payload = `Name: ${name}\nEmail: ${email}\nMessage: ${message}`;

    try {
      const response = await fetch('http://127.0.0.1:8080', {
        method: 'POST',
        headers: { 'Content-Type': 'text/plain' },
        body: payload
      });

      if (response.ok) {
        form.reset();
        if (typeof window.showToast === 'function') {
          window.showToast('Sent to C server! Thank you, ' + name + '.');
        } else {
          alert('Sent to C server!');
        }
      } else {
        alert('C server returned status: ' + response.status);
      }
    } catch (err) {
      console.error(err);
      alert('Could not connect to server.exe on port 8080.');
    }
  });
});