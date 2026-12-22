'use strict';

class MermaidEditor extends MermaidReactComponent
{
	constructor(props)
	{
		super(props);
		let code = '';
		if (typeof props.code === 'string')
		{
			code = props.code;
		}
		this.state = { source: code, svg: '', error: '', pending: true, fullscreen: false, sourceVisible: true, previewVisible: true, split: 50, renderRequest: 0, exporting: false, exportError: '' };
	}
	componentDidMount()
	{
		super.componentDidMount();
		this.escape = event => { if (event.key === 'Escape' && this.state.fullscreen) this.setFullscreen(false); };
		document.addEventListener('keydown', this.escape);
	}
	componentDidUpdate(previous)
	{
		if (previous.code !== this.props.code)
		{
			let code = '';
			if (typeof this.props.code === 'string')
			{
				code = this.props.code;
			}
			this.changeSource(code);
		}
	}
	componentWillUnmount()
	{
		document.removeEventListener('keydown', this.escape);
		if (this.state.fullscreen) document.body.style.overflow = this.previousBodyOverflow;
		super.componentWillUnmount();
	}
	setFullscreen(enabled)
	{
		if (enabled === this.state.fullscreen) return;
		if (enabled)
		{
			this.previousBodyOverflow = document.body.style.overflow;
			document.body.style.overflow = 'hidden';
		}
		else document.body.style.overflow = this.previousBodyOverflow;
		this.setState({ fullscreen: enabled });
	}
	changeSource(source)
	{
		this.setState({ source: source, pending: true, error: '' });
	}
	sourceKeyDown(event)
	{
		if (event.nativeEvent.isComposing)
		{
			return;
		}
		for (const modifier of ['ctrlKey', 'metaKey', 'altKey'])
		{
			if (event[modifier])
			{
				return;
			}
		}
		if (!['Enter', 'Tab'].includes(event.key))
		{
			return;
		}
		event.preventDefault();
		const editor = event.currentTarget;
		const source = editor.value;
		let start = editor.selectionStart;
		let end = editor.selectionEnd;
		const lineStart = source.slice(0, start).lastIndexOf('\n') + 1;
		const beforeCursor = source.slice(lineStart, start);
		let replacement = '    ';
		if (event.key === 'Enter')
		{
			replacement = '\n' + beforeCursor.match(/^[\t ]*/)[0];
		}
		else if (event.shiftKey)
		{
			// Remove only whitespace immediately before the cursor.
			const whitespace = beforeCursor.match(/(?:\t| {1,4})$/);
			if (!whitespace)
			{
				return;
			}
			end = start;
			start -= whitespace[0].length;
			replacement = '';
		}
		const nextSource = source.slice(0, start) + replacement + source.slice(end);
		const cursor = start + replacement.length;
		this.setState(
		{
			source: nextSource,
			pending: true,
			error: ''
		}, () =>
		{
			editor.setSelectionRange(cursor, cursor);
		});
	}
	updateRenderState(state, code)
	{
		this.setState(state, () => {
			if (state.pending === false && state.error === '' && state.svg && code === this.state.source)
			{
				const callback = this.getCallback(this.props.callbackUpdate);
				if (typeof callback === 'function')
				{
					callback(code);
				}
			}
		});
	}
	getCallback(callback)
	{
		if (typeof callback === 'string')
		{
			callback = window[callback];
		}
		if (typeof callback === 'function')
		{
			return callback;
		}
		return null;
	}
	save()
	{
		const callback = this.getCallback(this.props.callbackSave);
		if (callback)
		{
			callback(this.state.source);
		}
	}
	download(contents, type, filename)
	{
		const url = URL.createObjectURL(new Blob([contents], { type: type }));
		const link = document.createElement('a');
		link.href = url;
		link.download = filename;
		document.body.appendChild(link);
		link.click();
		link.remove();
		setTimeout(() => URL.revokeObjectURL(url), 1000);
	}
	async downloadPng()
	{
		if (this.state.exporting || !this.state.svg || this.state.pending || this.state.error)
		{
			return;
		}
		this.setState({ exporting: true, exportError: '' });
		try
		{
			const preview = this.panes.querySelector('.mermaidviewer-preview svg');
			if (!preview)
			{
				throw new Error('The rendered diagram is not available.');
			}
			const svg = preview.cloneNode(true);
			// Preserve page typography used to measure labels, including HTML in foreignObject.
			// The standalone SVG image does not inherit the editor's styles.
			const properties = [
				'font-family', 'font-size', 'font-weight', 'font-style', 'font-stretch',
				'font-variant', 'line-height', 'letter-spacing', 'word-spacing',
				'text-align', 'text-indent', 'text-transform', 'text-decoration',
				'white-space', 'word-break', 'overflow-wrap', 'direction',
				'color', 'box-sizing', 'margin-top', 'margin-right', 'margin-bottom', 'margin-left',
				'padding-top', 'padding-right', 'padding-bottom', 'padding-left'
			];
			const originals = [preview, ...preview.querySelectorAll('*')];
			const copies = [svg, ...svg.querySelectorAll('*')];
			for (let index = 0; index < originals.length; index++)
			{
				const computed = window.getComputedStyle(originals[index]);
				for (const property of properties)
				{
					copies[index].style.setProperty(property, computed.getPropertyValue(property), 'important');
				}
			}
			const bounds = svg.viewBox.baseVal;
			if (!Number.isFinite(bounds.width) || !Number.isFinite(bounds.height) || bounds.width <= 0 || bounds.height <= 0)
			{
				throw new Error('The diagram has no valid export dimensions.');
			}
			// Limit each side to 4096 pixels and the total bitmap to 16 million pixels.
			const scale = Math.min(2, 4096 / bounds.width, 4096 / bounds.height, Math.sqrt(16000000 / bounds.width / bounds.height));
			const width = Math.max(1, Math.floor(bounds.width * scale));
			const height = Math.max(1, Math.floor(bounds.height * scale));
			svg.setAttribute('width', width);
			svg.setAttribute('height', height);
			// The preview's resolved auto margins belong to the page, not the exported image.
			svg.style.setProperty('margin', '0', 'important');
			svg.style.setProperty('padding', '0', 'important');
			svg.style.setProperty('width', width + 'px', 'important');
			svg.style.setProperty('height', height + 'px', 'important');
			svg.style.setProperty('max-width', 'none', 'important');
			svg.style.setProperty('max-height', 'none', 'important');
			const serialized = new XMLSerializer().serializeToString(svg);
			const image = new Image();
			await new Promise((resolve, reject) => {
				image.onload = resolve;
				image.onerror = () => reject(new Error('The browser could not load the diagram for PNG export.'));
				// A self-contained data URL also supports SVG containing HTML labels.
				image.src = 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent(serialized);
			});
			const canvas = document.createElement('canvas');
			canvas.width = width;
			canvas.height = height;
			const context = canvas.getContext('2d');
			if (!context)
			{
				throw new Error('The browser could not create the PNG canvas.');
			}
			context.fillStyle = '#383d45';
			context.fillRect(0, 0, width, height);
			context.drawImage(image, 0, 0, width, height);
			const png = await new Promise(resolve => canvas.toBlob(resolve, 'image/png'));
			if (!png)
			{
				throw new Error('The browser could not encode the PNG image.');
			}
			if (this.IsMounted())
			{
				this.download(png, 'image/png', 'diagram.png');
			}
		}
		catch (error)
		{
			if (this.IsMounted())
			{
				this.setState({ exportError: 'Unable to download PNG: ' + String(error.message || error) });
			}
		}
		finally
		{
			if (this.IsMounted())
			{
				this.setState({ exporting: false });
			}
		}
	}
	togglePane(pane)
	{
		this.resizing = false;
		this.setState(state => {
			const next = { sourceVisible: state.sourceVisible, previewVisible: state.previewVisible };
			next[pane] = !next[pane];
			if (!next.sourceVisible && !next.previewVisible) next[pane === 'sourceVisible' ? 'previewVisible' : 'sourceVisible'] = true;
			return next;
		});
	}
	paneHeader(label, pane)
	{
		const direction = (pane === 'sourceVisible') === this.state[pane] ? 'left' : 'right';
		const action = (this.state[pane] ? 'Hide ' : 'Show ') + label;
		return e('div', { className: 'mermaideditor-heading' },
			e('span', { hidden: !this.state[pane] }, label),
			e('button', { type: 'button', className: 'mermaideditor-pane-toggle', title: action, 'aria-label': action, 'aria-expanded': this.state[pane], onClick: () => this.togglePane(pane) },
				e('span', { className: 'fa fa-chevron-' + direction, 'aria-hidden': true })));
	}
	startResize(event)
	{
		if (event.button !== 0) return;
		event.preventDefault();
		event.currentTarget.setPointerCapture(event.pointerId);
		this.resizing = true;
	}
	resize(event)
	{
		if (!this.resizing || !this.panes) return;
		const rect = this.panes.getBoundingClientRect();
		if (rect.width > 0) this.setState({ split: Math.max(25, Math.min(75, (event.clientX - rect.left) / rect.width * 100)) });
	}
	button(label, action, disabled = false)
	{
		return e('button', { type: 'button', onClick: action, disabled: disabled }, label);
	}
	renderMermaid()
	{
		const code = this.state.source;
		let pngLabel = 'Download PNG';
		if (this.state.exporting)
		{
			pngLabel = 'Exporting PNG...';
		}
		let viewLabel = 'Full Screen';
		if (this.state.fullscreen)
		{
			viewLabel = 'Exit Full Screen';
		}
		return e('div', { className: 'mermaideditor-editor' + (this.state.fullscreen ? ' mermaideditor-fullscreen' : '') },
			e('div', { className: 'mermaideditor-toolbar', role: 'toolbar', 'aria-label': 'Mermaid editor controls' },
				this.button('Download source', () => this.download(this.state.source, 'text/plain;charset=utf-8', 'diagram.mmd'), !code.trim() || !this.state.svg || this.state.pending || !!this.state.error),
				this.button('Download SVG', () => this.download(this.state.svg, 'image/svg+xml;charset=utf-8', 'diagram.svg'), !this.state.svg || this.state.pending || !!this.state.error),
				this.button(pngLabel, () => this.downloadPng(), !this.state.svg || this.state.pending || !!this.state.error || this.state.exporting),
				e('a', { className: 'mermaideditor-docs', href: 'https://mermaid.js.org/intro/', target: '_blank', rel: 'noopener noreferrer' }, 'Mermaid docs'),
				e('span', { className: 'mermaideditor-view-controls' },
					this.button(viewLabel, () => this.setFullscreen(!this.state.fullscreen)),
					this.getCallback(this.props.callbackSave) && e('button', { type: 'button', className: 'mermaideditor-save', onClick: () => this.save() }, 'Save'))),
			e('div', { className: 'mermaideditor-panes', ref: element => { this.panes = element; } },
				e('section', { style: this.state.sourceVisible ? { flexGrow: this.state.previewVisible ? this.state.split : 1 } : {}, className: 'mermaideditor-pane' + (this.state.sourceVisible ? '' : ' mermaideditor-pane-collapsed'), 'aria-label': 'Mermaid source' },
					this.paneHeader('Mermaid source', 'sourceVisible'),
					e('textarea', { hidden: !this.state.sourceVisible, value: this.state.source, wrap: 'off', spellCheck: false, autoCapitalize: 'off', autoCorrect: 'off', 'aria-label': 'Mermaid source', 'aria-invalid': !!this.state.error, onChange: event => this.changeSource(event.target.value), onKeyDown: event => this.sourceKeyDown(event) })),
				this.state.sourceVisible && this.state.previewVisible && e('div', {
					className: 'mermaideditor-divider', role: 'separator', tabIndex: 0, 'aria-label': 'Resize editor panes', 'aria-orientation': 'vertical', 'aria-valuemin': 25, 'aria-valuemax': 75, 'aria-valuenow': Math.round(this.state.split),
					onPointerDown: event => this.startResize(event), onPointerMove: event => this.resize(event),
					onPointerUp: () => { this.resizing = false; }, onPointerCancel: () => { this.resizing = false; }, onLostPointerCapture: () => { this.resizing = false; },
					onKeyDown: event => {
						if (event.key === 'ArrowLeft' || event.key === 'ArrowRight')
						{
							event.preventDefault();
							this.setState(state => ({ split: Math.max(25, Math.min(75, state.split + (event.key === 'ArrowLeft' ? -5 : 5))) }));
						}
					}
				}),
				e(MermaidViewer, {
					source: this.state.source, renderRequest: this.state.renderRequest, visible: this.state.previewVisible,
					onRenderState: state => this.updateRenderState(state, code),
					sourceVisible: this.state.sourceVisible, split: this.state.split,
					header: this.paneHeader('Diagram preview', 'previewVisible') })),
			e('div', { className: 'mermaideditor-status', role: 'status' },
				this.state.pending ? 'Rendering...' : this.state.error ? 'Preview is out of date' : this.state.svg ? 'Diagram rendered' : 'Enter Mermaid source to begin'),
			this.state.exportError && e('div', { className: 'mermaideditor-error', role: 'alert' }, this.state.exportError),
			this.state.error && e('div', { className: 'mermaideditor-error', role: 'alert' },
				e('p', {}, 'Unable to render this source. The preview retains the last valid diagram. Correct the source to update the preview.'),
				e('pre', {}, this.state.error)));
	}
}
